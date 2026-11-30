"""3D printable A-SMU enclosure, 240 x 110 x 300 mm, CadQuery.

Recessed removable front/rear in grooves. Rear with IEC aperture and fan vents. Two-piece shells fit
CORE One INDX; separate rails and bolted joining straps. No metal variant edits.
X=width,Y=front to rear,Z=up. STL exports are individually oriented for printing.
"""
from pathlib import Path
from itertools import combinations
import json
import math
import struct
from collections import Counter
import cadquery as cq
from ASMU_Frontausschnitte import apply_front_cutouts
from ASMU_Rueckausschnitte import apply_rear_cutouts, preview_rear

ROOT=Path(__file__).resolve().parent


def box(x,y,z,dx,dy,dz):
    return cq.Workplane('XY').box(dx,dy,dz,centered=False).translate((x,y,z))


def bore(origin,direction,diameter,length):
    return cq.Solid.makeCylinder(diameter/2,length,cq.Vector(*origin),cq.Vector(*direction))


def flip(wp,p):
    return wp.rotate((0,0,0),(0,1,0),180).translate((p['width'],0,p['height']))


def build(p):
    w,h,d,t=[p[k] for k in ('width','height','depth','wall')]
    g=p['seam_gap'];half=(h-g)/2
    assert t>p['outer_radius']>0
    ro=p['outer_radius']
    outer=box(0,0,0,w,d,half).edges('|Y and <Z').fillet(ro)
    bottom=outer.cut(box(t,-1,t,w-2*t,d+2,half+1))
    rim=t+p['groove_depth'];rl=p['rim_length']
    for y in (0,d-rl):
        reinforcement=box(0,y,0,w,rl,half).cut(box(rim,y-1,rim,w-2*rim,rl+2,half+1))
        bottom=bottom.union(reinforcement.intersect(outer))
    top=flip(bottom,p)
    pt=p['panel_thickness'];gw=p['groove_width'];ps=p['panel_setback']
    for y in (ps-(gw-pt)/2,d-ps-pt-(gw-pt)/2):
        slot=box(t,y,t,w-2*t,gw,h-2*t)
        bottom=bottom.cut(slot);top=top.cut(slot)
    # Display width from old sketch; 97-mm frame height supplied by user.
    # Relieve the front reinforcement BEHIND the panel, preserving shell wall.
    dx0,dz0,dx1,dz1=p['display_reference_bbox_xz']
    relief=box(dx0-.3,ps+pt+(gw-pt)/2,t,dx1-dx0+.6,
               rl-ps-pt-(gw-pt)/2+.1,h-2*t)
    bottom=bottom.cut(relief);top=top.cut(relief)
    parts={'Boden':bottom,'Deckel':top}
    for name,x,sign in [('Steg_links',t+p['rail_clearance'],1),
                         ('Steg_rechts',w-t-p['rail_clearance'],-1)]:
        # Total thickness INCLUDING the 0.2-mm screw contact pads is 6 mm.
        body_thickness=p['rail_thickness']-p['rail_clearance']
        rx=x if sign==1 else x-body_thickness
        rail=box(rx,p['rail_end_inset'],(h-p['rail_height'])/2,
                 body_thickness,d-2*p['rail_end_inset'],p['rail_height'])
        # Contact pads bridge the 0.2-mm sliding clearance at the screws only.
        for y in p['screw_y']:
            for z in p['screw_z']:
                rail=rail.union(bore((x,y,z),(-sign,0,0),9,p['rail_clearance']))
                rail=rail.cut(bore((x-sign*(p['rail_clearance']+.01),y,z),(sign,0,0),
                                  p['insert_bore'],p['insert_depth']+.01))
                shell='Boden' if z<h/2 else 'Deckel'
                start=-1 if sign==1 else w+1
                parts[shell]=parts[shell].cut(bore((start,y,z),(sign,0,0),p['screw_clearance'],t+2))
        parts[name]=rail.clean()
    vents=[]
    for x in p['slot_bank_x']:
        for k in range(p['slot_count_per_bank']):
            y=p['slot_y_start']+k*p['slot_pitch']
            vents.append(cq.Workplane('XY',origin=(0,0,h-t-1)).center(x,y)
                         .slot2D(p['slot_length'],p['slot_width']).extrude(t+2).val())
    parts['Deckel']=parts['Deckel'].cut(cq.Compound.makeCompound(vents)).clean()
    pc=t+p['panel_edge_clearance']
    parts['Frontplatte']=box(pc,ps,pc,w-2*pc,pt,h-2*pc)
    parts['Rueckplatte']=box(pc,d-ps-pt,pc,w-2*pc,pt,h-2*pc)
    parts,cutmeta=apply_front_cutouts(parts,p,ROOT/'Front_Quelle.sc')
    parts,rear_meta=apply_rear_cutouts(parts,p)
    cutmeta['rear_panel']=rear_meta
    # Full-width joining bars on BOTH planar faces; M3 brass insert pockets.
    bar=box((w-p['join_width'])/2,p['split_y']-p['join_depth']/2,t,
            p['join_width'],p['join_depth'],p['join_thickness'])
    for x in p['join_x']:
        for y in p['join_y']:
            bar=bar.cut(bore((x,y,t-.01),(0,0,1),p['insert_bore'],p['insert_depth']+.01))
            parts['Boden']=parts['Boden'].cut(bore((x,y,-1),(0,0,1),p['screw_clearance'],t+2))
            parts['Deckel']=parts['Deckel'].cut(bore((w-x,y,h-t-1),(0,0,1),p['screw_clearance'],t+2))
    parts['Steg_Boden']=bar.clean()
    topbar=flip(bar,p)
    # Keep all lid vents open through the lid joining bar as well.
    bar_vents=[]
    for x in p['slot_bank_x']:
        for k in range(p['slot_count_per_bank']):
            y=p['slot_y_start']+k*p['slot_pitch']
            bar_vents.append(cq.Workplane('XY',origin=(0,0,h-t-p['join_thickness']-1)).center(x,y)
                             .slot2D(p['slot_length'],p['slot_width']).extrude(p['join_thickness']+2).val())
    parts['Steg_Deckel']=topbar.cut(cq.Compound.makeCompound(bar_vents)).clean()
    # Symmetric nominal 150 / 150 mm butt joint; no length removed.
    whole={name:parts[name].clean() for name in ('Boden','Deckel')}
    for name in ('Boden','Deckel'):
        wp=parts.pop(name)
        a=p['split_y']-p['split_gap']/2;b=p['split_y']+p['split_gap']/2
        parts[name+'_vorne']=wp.intersect(box(-1,-1,-1,w+2,a+1,h+2)).clean()
        parts[name+'_hinten']=wp.intersect(box(-1,b,-1,w+2,d-b+1,h+2)).clean()
    return {k:v.clean() for k,v in parts.items()},whole,cutmeta


COLORS={'Boden_vorne':(.28,.31,.36),'Boden_hinten':(.28,.31,.36),
        'Deckel_vorne':(.28,.31,.36),'Deckel_hinten':(.28,.31,.36),
        'Frontplatte':(.79,.81,.84),'Rueckplatte':(.50,.55,.62),
        'Steg_links':(.83,.55,.20),'Steg_rechts':(.83,.55,.20),
        'Steg_Boden':(.83,.55,.20),'Steg_Deckel':(.83,.55,.20)}


def shift_for(name,exploded=False):
    if not exploded:return (0,0,0)
    if name.startswith('Deckel') or name=='Steg_Deckel':return (0,0,75)
    if name=='Frontplatte':return (0,-45,0)
    if name=='Rueckplatte':return (0,45,0)
    return (0,0,0)


def assembly(parts,exploded=False):
    a=cq.Assembly(name='ASMU_Druckgehaeuse_110mm')
    for name,wp in parts.items():
        a.add(wp,name=name,color=cq.Color(*COLORS.get(name,(.59,.66,.73))),
              loc=cq.Location(cq.Vector(*shift_for(name,exploded))))
    return a


def print_orientation(name,wp,p):
    if name.startswith('Deckel'):
        wp=flip(wp,p)
    elif name=='Steg_Boden':
        # Insert pockets face upward; continuous opposite face is on bed.
        wp=flip(wp,p)
    elif name=='Steg_Deckel':
        pass  # Pockets face upward in assembly coordinates already.
    elif name in ('Frontplatte','Rueckplatte'):
        wp=wp.rotate((0,0,0),(1,0,0),90)
    elif name in ('Steg_links','Steg_rechts'):
        # Make insert bores vertical and face up, 260-mm length diagonal on bed.
        angle=90 if name.endswith('links') else -90
        wp=wp.rotate((0,0,0),(0,1,0),angle)
        wp=wp.rotate((0,0,0),(0,0,1),-50)
    b=wp.val().BoundingBox()
    return wp.translate((-b.xmin,-b.ymin,-b.zmin))


def stl_check(path):
    raw=path.read_bytes();n=struct.unpack_from('<I',raw,80)[0]
    assert len(raw)==84+50*n
    edges=Counter();volume=0.0
    for i in range(n):
        vals=struct.unpack_from('<12fH',raw,84+50*i)
        v=[tuple(round(x,5) for x in vals[j:j+3]) for j in (3,6,9)]
        # Include only non-degenerate triangles in the topology check.
        assert len(set(v))==3,(path.name,i)
        for a,b in ((v[0],v[1]),(v[1],v[2]),(v[2],v[0])):
            edges[tuple(sorted((a,b)))]+=1
        a,b,c=v
        volume+=(a[0]*(b[1]*c[2]-b[2]*c[1])+a[1]*(b[2]*c[0]-b[0]*c[2])+a[2]*(b[0]*c[1]-b[1]*c[0]))/6
    assert all(n==2 for n in edges.values()),(path.name,Counter(edges.values()))
    assert volume>0,(path.name,volume)
    return {'triangles':n,'closed_two_manifold_edges':True,'mesh_volume_mm3':round(volume,3)}


def validate(parts,p,out,cutmeta):
    from OCP.BRepTools import BRepTools
    for wp in parts.values():BRepTools.Clean_s(wp.val().wrapped)
    report={'unit':'mm','parts':{},'collisions':{},'lid_lifts_mm':[],
            'printer_xyz_mm':p['printer_xyz'],'brim_allowance_mm':p['brim_allowance'],
            'strength':'not assessed','holes_lowered_mm':p['upper_right_drop']}
    for name,wp in parts.items():
        sh=wp.val();assert sh.isValid() and len(sh.Solids())==1,name
        imported=cq.importers.importStep(str(out/f'{name}.step')).val()
        assert imported.isValid() and len(imported.Solids())==1
        assert abs(imported.Volume()-sh.Volume())<.02
        pr=print_orientation(name,wp,p);bb=pr.val().BoundingBox()
        sizes=[bb.xlen,bb.ylen,bb.zlen]
        assert sizes[0]+2*p['brim_allowance']<=p['printer_xyz'][0]+1e-5,(name,sizes)
        assert sizes[1]+2*p['brim_allowance']<=p['printer_xyz'][1]+1e-5,(name,sizes)
        assert sizes[2]<=p['printer_xyz'][2]+1e-5
        mesh=stl_check(ROOT/'STL'/f'{name}.stl')
        assert abs(mesh['mesh_volume_mm3']-sh.Volume())/sh.Volume()<.005,(name,mesh)
        report['parts'][name]={'valid_solid':True,'step_roundtrip':True,
                               'print_XYZ_mm':[round(v,3) for v in sizes],
                               'fits_with_brim':True,**mesh}
    for (na,a),(nb,b) in combinations(parts.items(),2):
        v=a.val().intersect(b.val()).Volume()
        assert v<1e-4,(na,nb,v)
        report['collisions'][na+'/'+nb]=round(v,8)
    moving=[k for k in parts if k.startswith('Deckel') or k=='Steg_Deckel']
    stationary=[k for k in parts if k not in moving]
    for dz in [.15,1,4,8,15,40,80]:
        for m in moving:
            for s in stationary:
                assert parts[m].val().translate((0,0,dz)).intersect(parts[s].val()).Volume()<1e-4,(m,s,dz)
        report['lid_lifts_mm'].append(dz)
    for name in ('Frontplatte','Rueckplatte'):
        for dz in [.15,1,10,70,110]:
            for n in ('Boden_vorne','Boden_hinten'):
                assert parts[name].val().translate((0,0,dz)).intersect(parts[n].val()).Volume()<1e-4,(name,n,dz)
    report['panels_insert_from_above_without_lid']=True
    dx0,dz0,dx1,dz1=p['display_reference_bbox_xz']
    frame=box(dx0,p['panel_setback']+p['panel_thickness'],dz0,dx1-dx0,6,dz1-dz0)
    for name in ('Boden_vorne','Boden_hinten','Deckel_vorne','Deckel_hinten'):
        assert frame.val().intersect(parts[name].val()).Volume()<1e-4,('display frame clearance',name)
    report['display_reference_136x97_clear_of_shells']=True
    report['display_frame_height_mm']=dz1-dz0
    report['display_frame_vertical_margins_mm']=[dz0-p['wall'],p['height']-p['wall']-dz1]
    front=parts['Frontplatte'];fb=front.val().BoundingBox()
    assert len(front.faces('<Y').val().innerWires())==8
    for c in cutmeta['cutouts']:
        x,z=c['global_center_xz_mm']
        assert fb.xmin<x-c['width_mm']/2 and x+c['width_mm']/2<fb.xmax
        assert fb.zmin<z-c['height_mm']/2 and z+c['height_mm']/2<fb.zmax
    b=cq.Compound.makeCompound([v.val() for v in parts.values()]).BoundingBox()
    dims=[b.xlen,b.ylen,b.zlen]
    assert all(abs(a-b)<1e-5 for a,b in zip(dims,[p['width'],p['depth'],p['height']])),dims
    report['assembly_XYZ_mm']=[round(v,4) for v in dims]
    imported=cq.importers.importStep(str(out/'ASMU_Druckgehaeuse_110mm.step')).val()
    assert imported.isValid() and len(imported.Solids())==len(parts)
    report['assembly_step_solids']=len(parts)
    report['front_cutouts']=cutmeta
    report['rear_panel']=cutmeta['rear_panel']
    # Verify the requested absolute vertical moves from the preceding model.
    before=json.loads((ROOT/'Front_Vorversion_100mm.json').read_text())
    deltas=[]
    for old,new in zip(before['cutouts'],cutmeta['cutouts']):
        assert old['curves']==new['curves']
        assert abs(old['width_mm']-new['width_mm'])<1e-7
        assert abs(old['height_mm']-new['height_mm'])<1e-7
        dx=new['global_center_xz_mm'][0]-old['global_center_xz_mm'][0]
        dz=new['global_center_xz_mm'][1]-old['global_center_xz_mm'][1]
        if new['type']=='Buchse_abgeflacht':expected=p['jack_raise']
        elif new['curves']==['c5']:expected=p['switch_raise']
        elif new['curves'] in (['c3'],['c4']):expected=0
        else:expected=(p['height']-p['front_reference_height'])/2
        assert abs(dx)<1e-7 and abs(dz-expected)<1e-7,(new,dx,dz,expected)
        deltas.append({'curves':new['curves'],'delta_xz_mm':[round(dx,6),round(dz,6)]})
    report['front_moves_from_previous_version']=deltas
    prev=json.loads((ROOT/'Front_Vorversion_110mm_R1.json').read_text())
    for old,new in zip(prev['cutouts'],cutmeta['cutouts']):
        assert old['curves']==new['curves']
        delta=[b-a for a,b in zip(old['global_center_xz_mm'],new['global_center_xz_mm'])]
        target=-10 if new['type']=='Buchse_abgeflacht' else 0
        assert abs(delta[0])<1e-7 and abs(delta[1]-target)<1e-7,(new['curves'],delta)
    report['sense_output_drop_from_previous_110mm_revision']=10
    report['shell_halves_length_mm']={name:round(parts[name].val().BoundingBox().ylen,6)
                                     for name in ('Boden_vorne','Boden_hinten','Deckel_vorne','Deckel_hinten')}
    assert all(abs(v-150)<1e-6 for v in report['shell_halves_length_mm'].values())
    report['side_fasteners']={'per_half_per_side_per_shell':2,'total':16,'y_mm':p['screw_y'],'z_mm':p['screw_z']}
    report['bottom_and_lid_bars']={'count':2,'size_mm':[p['join_width'],p['join_depth'],p['join_thickness']],
                                  'screws_per_half_per_bar':2,'total_screws':8,
                                  'insert_pockets_total':8,'nuts':0}
    report['inserts']={'nominal_outer_diameter_mm':p['insert_bore'],'length_mm':p['insert_depth'],
                       'remaining_wall_mm':p['join_thickness']-p['insert_depth'],
                       'pilot_fit':'nominal bore; establish insertion fit using coupon'}
    assert p['join_thickness']-p['insert_depth']>=.299999
    assert p['rail_thickness']-p['insert_depth']>=.299999
    for name in ('Steg_links','Steg_rechts'):
        assert abs(parts[name].val().BoundingBox().xlen-p['rail_thickness'])<1e-6
    return report


def coupon(p):
    # Match the 6-mm bars and 5.7-mm sleeve length; three insertion fits.
    thick=p['join_thickness'];floor=thick-p['insert_depth']
    sample=box(0,0,0,38,18,thick)
    for x in (8,19,30):
        sample=sample.cut(bore((x,9,floor),(0,0,1),p['insert_bore']+(x-30)/110,p['insert_depth']+.1))
        sample=sample.cut(bore((x,9,-.1),(0,0,1),p['screw_clearance'],floor+.2))
    return sample.clean()


def main():
    p=json.loads((ROOT/'parameter.json').read_text())
    out=ROOT/'CAD';stl=ROOT/'STL';out.mkdir(exist_ok=True);stl.mkdir(exist_ok=True)
    parts,whole,cutmeta=build(p)
    for name,wp in parts.items():
        cq.exporters.export(wp,str(out/f'{name}.step'))
        cq.exporters.export(print_orientation(name,wp,p),str(stl/f'{name}.stl'),tolerance=.04,angularTolerance=.12)
    # Large-printer reference models, outside the fitted STL directory.
    for name,wp in whole.items():
        cq.exporters.export(wp,str(out/f'{name}_ungeteilt.step'))
    assembly(parts).save(str(out/'ASMU_Druckgehaeuse_110mm.step'))
    assembly(parts,True).save(str(out/'ASMU_Explosionsansicht.step'))
    sample=coupon(p)
    cq.exporters.export(sample,str(stl/'Teststueck_M3_Huelsen.stl'),tolerance=.04,angularTolerance=.12)
    report=validate(parts,p,out,cutmeta)
    report['coupon']=stl_check(stl/'Teststueck_M3_Huelsen.stl')
    (out/'Pruefprotokoll.json').write_text(json.dumps(report,indent=2,ensure_ascii=False))
    from Vorschau import preview
    preview(parts,p,out)
    preview_rear(parts,p,out)
    print(json.dumps({'parts':len(parts),'dimensions':report['assembly_XYZ_mm'],'all_print_parts_fit':True,'upper_right_drop':p['upper_right_drop']}))


if __name__=='__main__':main()
