"""Rear panel apertures, with dimensions stated in EXTERNAL REAR VIEW.

Rear view horizontal u=0 is housing's rear LEFT edge; global CAD X=width-u.
Z=0 is housing bottom. IEC left inset is a stated 20-mm design assumption.
Fan screw pattern and depth are not supplied and are not invented here.
"""
import math
import copy
import json
import cadquery as cq


def apply_rear_cutouts(parts,p):
    result=copy.copy(parts)
    sh=parts['Rueckplatte'].val();bb=sh.BoundingBox()
    w=p['width'];iw=p['rear_iec_width'];ih=p['rear_iec_height'];r=p['rear_iec_radius']
    u0=p['rear_iec_left'];z0=p['rear_iec_bottom']
    gx=w-u0-iw
    iec=(cq.Workplane('XY').box(iw,bb.ylen+2,ih,centered=False)
         .translate((gx,bb.ymin-1,z0)).edges('|Y').fillet(r).val())
    cx=p['rear_fan_right'];cz=p['rear_fan_bottom']
    field=p['rear_vent_field'];sw=p['rear_vent_width'];count=p['rear_vent_count']
    pitch=(field-sw)/(count-1)
    cutters=[iec];slot_centres=[]
    for i in range(count):
        z=cz-field/2+sw/2+i*pitch
        cutter=(cq.Workplane('XZ',origin=(cx,bb.ymax+1,z))
                .slot2D(field,sw).extrude(bb.ylen+2).val())
        cutters.append(cutter);slot_centres.append(z)
    for a in range(len(cutters)):
        for b in range(a):assert cutters[a].intersect(cutters[b]).Volume()<1e-7
        cb=cutters[a].BoundingBox()
        assert cb.xmin>bb.xmin and cb.xmax<bb.xmax
        assert cb.zmin>bb.zmin and cb.zmax<bb.zmax
    result['Rueckplatte']=parts['Rueckplatte'].cut(cq.Compound.makeCompound(cutters)).clean()
    rear=result['Rueckplatte'];rs=rear.val()
    assert rs.isValid() and len(rs.Solids())==1
    face=rear.faces('>Y').val()
    assert len(face.innerWires())==count+1
    area_iec=iw*ih-(4-math.pi)*r*r
    area_slot=(field-sw)*sw+math.pi*(sw/2)**2
    removed=sh.Volume()-rs.Volume()
    assert abs(removed-(area_iec+count*area_slot)*bb.ylen)<1e-5
    # Verify exact cutter envelope against requested geometry and rear orientation.
    ib=iec.BoundingBox();vb=cq.Compound.makeCompound(cutters[1:]).BoundingBox()
    assert abs(ib.xlen-61)<1e-7 and abs(ib.zlen-30)<1e-7
    assert abs(w-ib.xmax-u0)<1e-7 and abs(ib.zmin-z0)<1e-7
    assert abs(vb.xlen-field)<1e-7 and abs(vb.zlen-field)<1e-7
    assert abs((vb.xmin+vb.xmax)/2-cx)<1e-7
    assert abs((vb.zmin+vb.zmax)/2-cz)<1e-7
    meta={'view':'rear exterior; u from housing left, z from housing bottom',
          'cad_transform':'global X = housing width - rear-view u',
          'iec':{'width_mm':iw,'height_mm':ih,'corner_radius_mm':r,
                 'rear_left_mm':u0,'housing_bottom_mm':z0,
                 'global_bounds_xz_mm':[ib.xmin,ib.xmax,ib.zmin,ib.zmax],
                 'left_offset_status':'20 mm assumed; bottom 20 mm specified'},
          'fan':{'body_reference_mm':[60,60],
                 'centre_from_rear_left_bottom_mm':[w-cx,cz],
                 'centre_from_right_mm':cx,
                 'vent_field_mm':[field,field],
                 'slot_count':count,'slot_width_mm':sw,'slot_length_mm':field,
                 'material_web_mm':pitch-sw,'slot_centres_z_mm':slot_centres,
                 'open_area_mm2':count*area_slot,
                 'screw_holes':'not specified; none added'},
          'through_apertures':count+1,'removed_volume_mm3':removed}
    return result,meta


def preview_rear(parts,p,out):
    """Dimensioned rear drawing; boundary edges sampled from actual CAD face."""
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    from matplotlib.patches import Rectangle
    from matplotlib.ticker import MultipleLocator
    plt.rcParams.update({'font.family':'DejaVu Sans','font.size':10})
    fig,ax=plt.subplots(figsize=(15.8,8.6),facecolor='#f4f6f8')
    ax.set_facecolor('#f4f6f8');w=p['width'];h=p['height']
    pc=p['wall']+p['panel_edge_clearance']
    ax.add_patch(Rectangle((0,0),w,h,facecolor='none',edgecolor='#8b98a6',lw=1.1,linestyle='--'))
    ax.add_patch(Rectangle((pc,pc),w-2*pc,h-2*pc,facecolor='#edf0f3',edgecolor='none'))
    face=parts['Rueckplatte'].faces('>Y').val()
    for wire in face.Wires():
        for edge in wire.Edges():
            n=2 if edge.geomType()=='LINE' else 35
            pos=[edge.positionAt(i/(n-1)) for i in range(n)]
            ax.plot([w-v.x for v in pos],[v.z for v in pos],color='#25384a',lw=1)
    fu=w-p['rear_fan_right'];fz=p['rear_fan_bottom'];field=p['rear_vent_field']
    ax.add_patch(Rectangle((fu-30,fz-30),60,60,facecolor='none',edgecolor='#8c9eac',lw=1,linestyle='--'))
    ax.plot([fu-4,fu+4],[fz,fz],color='#c16a20',lw=1.2)
    ax.plot([fu,fu],[fz-4,fz+4],color='#c16a20',lw=1.2)
    def dim(a,b,label,offset=(0,0)):
        ax.annotate('',xy=b,xytext=a,arrowprops={'arrowstyle':'<->','color':'#446782','lw':1})
        ax.text((a[0]+b[0])/2+offset[0],(a[1]+b[1])/2+offset[1],label,
                ha='center',va='center',color='#274960',fontsize=10,
                bbox={'facecolor':'#f4f6f8','edgecolor':'none','pad':1})
    u0=p['rear_iec_left'];z0=p['rear_iec_bottom'];iw=p['rear_iec_width'];ih=p['rear_iec_height']
    dim((u0,z0+ih+9),(u0+iw,z0+ih+9),'61 mm',(0,3))
    dim((u0+iw+9,z0),(u0+iw+9,z0+ih),'30 mm',(6,0))
    dim((8,0),(8,z0),'20 mm',(-8,0))
    dim((0,8),(u0,8),'20 mm¹',(0,-5))
    ax.text(u0+iw/2,z0+ih/2,'Kaltgerätebuchse\n61 × 30 · R 2,5',ha='center',va='center',fontsize=11,color='#25384a')
    dim((fu-field/2,fz+field/2+8),(fu+field/2,fz+field/2+8),'70 mm',(0,3))
    dim((fu+field/2+8,fz-field/2),(fu+field/2+8,fz+field/2),'70 mm',(7,0))
    dim((fu-45,0),(fu-45,fz),'45 mm',(-8,0))
    dim((fu,h-10),(w,h-10),'60 mm',(0,3))
    ax.plot([fu,fu],[fz,h-7],lw=.7,ls=':',color='#9aabb9')
    ax.text(fu,3,'Lüfter 60 × 60',ha='center',va='bottom',color='#5b7184',fontsize=9)
    ax.set_xlim(-16,w+16);ax.set_ylim(-17,h+7);ax.set_aspect('equal')
    ax.set_xlabel('Rückansicht von außen – links / rechts wie im Bild',labelpad=12)
    ax.set_ylabel('Höhe über Gehäuseboden [mm]')
    ax.set_xticks([0,20,60,100,140,180,220,240]);ax.yaxis.set_major_locator(MultipleLocator(20))
    ax.spines[['top','right']].set_visible(False)
    ax.spines[['left','bottom']].set_color('#b4bfc9');ax.tick_params(colors='#657787')
    fig.suptitle('A–SMU · Rückplatte mit Netzbuchse und Lüftung',x=.10,y=.965,ha='left',fontsize=21,fontweight='bold',color='#1d3043')
    fig.text(.10,.905,'Gehäuse 240 × 110 mm · Platte 233,6 × 103,6 × 3 mm · Schlitzfeld 70 × 70 mm',fontsize=12,color='#586f82')
    fig.text(.10,.045,'¹ Linker Abstand 20 mm angenommen. Alle Positionsmaße ab Gehäuseaußenkante. Lüfterbohrbild noch nicht angegeben.',fontsize=10,color='#586f82')
    fig.subplots_adjust(left=.10,right=.96,bottom=.17,top=.85)
    fig.savefig(out/'ASMU_Rueckplatte_Vorschau.png',dpi=130,facecolor=fig.get_facecolor())
    plt.close(fig)
