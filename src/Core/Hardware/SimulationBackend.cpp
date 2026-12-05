#include "HardwareBackend.h"
#include <float.h>
namespace Hardware {
namespace {
// Fixed illustrative silicon diode: Shockley junction plus series resistance.
// No reverse breakdown, capacitance or temperature dynamics.
constexpr double DiodeIs=1e-9, DiodeNVt=0.04, DiodeRs=5.0;
double DiodeVoltage(double current) {
    return DiodeNVt*log1p(current/DiodeIs)+DiodeRs*current;
}
double DiodeCurrent(double voltage) {
    if(voltage==0) return 0;
    // Solve for junction voltage. Bounded positive endpoint avoids exp overflow,
    // including large source requests. Negative exponent is always safe.
    double low=voltage<0?voltage:0;
    double high=voltage<0?0:fmin(voltage,DiodeNVt*log1p(voltage/(DiodeRs*DiodeIs)));
    for(unsigned n=0;n<40;++n) {
        const double junction=(low+high)*0.5;
        const double terminal=junction+DiodeRs*DiodeIs*expm1(junction/DiodeNVt);
        if(terminal<voltage) low=junction;else high=junction;
    }
    return DiodeIs*expm1((low+high)*0.5/DiodeNVt);
}
// Stateless timestamp hash: repeated reads during auto-ranging use the same noise.
// Separate channel salts keep voltage/current noise independent, with no RAM buffer.
double NoiseFactor(uint32_t time,uint32_t salt) {
    uint32_t value=time^salt;
    value^=value>>16;value*=0x7feb352du;
    value^=value>>15;value*=0x846ca68bu;value^=value>>16;
    return 1.0+0.0001*(2.0*(value>>8)/16777215.0-1.0);
}
}

bool SimulationBackend::ReadElectrical(uint32_t now,Measurement& result) {
    result=Measurement();result.TimeMs=now;
    auto r=_request;
    r.voltage=_output.State().source;
    const double injection=_settings.externalCurrent;
    if(!isfinite(r.voltage) || !isfinite(r.compliance) || r.compliance<0 ||
       !isfinite(r.voltageRange) || r.voltageRange<=0 || !isfinite(r.currentRange) || r.currentRange<=0 ||
       !isfinite(injection) || !isfinite(_settings.resistance) || _settings.resistance<=0 ||
       static_cast<unsigned>(_settings.load)>static_cast<unsigned>(LoadType::Diode)) {
        result.Fault=Error::InvalidConfiguration;return true;
    }
    // The internal node is separate from the load beyond K5. A disconnected
    // high-Z stage retains its last simulated voltage and discharges through
    // the illustrative internal measurement/bleeder path. External injection
    // cannot cross an open K5. Re-applying a request must not restart decay.
    if(_output.State().sensePath==SensePath::Internal) {
        if(_internalDisconnected) {
            const uint32_t elapsed=now-_internalTimeMs;
            _internalVoltage*=exp(-double(elapsed)/InternalDischargeTimeMs);
        }
        _internalDisconnected=true;_internalTimeMs=now;
        result.Voltage=float(_internalVoltage);
        result.Current=0; // No closed path through the output-current shunt.
        if(fabs(_internalVoltage)>r.voltageRange) result.Flags|=VoltageOverrange;
        return true;
    }
    _internalDisconnected=false;
    if(!r.output) {
        double voltage=0, current=0;
        if(r.offMode==OutputOffMode::Zero) current=-injection;
        else if(r.offMode==OutputOffMode::ZHigh) {
            if(_settings.load==LoadType::Resistor) voltage=injection*_settings.resistance;
            else if(_settings.load==LoadType::Diode && injection>-DiodeIs) voltage=DiodeVoltage(injection);
            else if(injection!=0 && _settings.load!=LoadType::Short) {
                result.Fault=Error::InvalidConfiguration;return true;
            }
        }
        if(!isfinite(voltage) || fabs(voltage)>FLT_MAX || fabs(current)>FLT_MAX) {
            result.Fault=Error::NumericOverflow;return true;
        }
        _internalVoltage=voltage;_internalTimeMs=now;
        result.Mode=r.offMode==OutputOffMode::Zero?Regulation::CV:Regulation::Off;
        result.Voltage=voltage==0?0:float(voltage);result.Current=current==0?0:float(current);
        if(fabs(voltage)>r.voltageRange) result.Flags|=VoltageOverrange;
        if(fabs(current)>r.currentRange) result.Flags|=CurrentOverrange;
        return true;
    }
    double u=r.voltage,i=-injection;Regulation mode=Regulation::CV;
    const double sign=r.voltage>0?1:r.voltage<0?-1:0;
    if(_settings.load==LoadType::Diode) {
        if(r.voltageMode) {
            i=DiodeCurrent(u)-injection;
            if(fabs(i)>r.compliance) {
                i=copysign(r.compliance,i);u=DiodeVoltage(i+injection);mode=Regulation::CC;
            }
        } else {
            i=r.voltage;mode=Regulation::CC;
            const double minimum=DiodeCurrent(-r.compliance)-injection;
            const double maximum=DiodeCurrent(r.compliance)-injection;
            if(i<minimum) {u=-r.compliance;i=minimum;mode=Regulation::CV;}
            else if(i>maximum) {u=r.compliance;i=maximum;mode=Regulation::CV;}
            else u=DiodeVoltage(i+injection);
        }
    }
    else if(!r.voltageMode) {
        i=r.voltage;u=0;mode=Regulation::CC;
        if(_settings.load==LoadType::Open) {u=(i+injection)==0?0:copysign(r.compliance,i+injection);i=-injection;mode=Regulation::CV;}
        else if(_settings.load==LoadType::Resistor) {
            u=(i+injection)*_settings.resistance;
            if(fabs(u)>r.compliance) {u=copysign(r.compliance,u);i=u/_settings.resistance-injection;mode=Regulation::CV;}
        }
    }
    else if(_settings.load==LoadType::Short) {u=0;i=sign*r.compliance;mode=sign?Regulation::CC:Regulation::CV;}
    else if(_settings.load==LoadType::Resistor) {
        i=u/_settings.resistance-injection;
        // Compare at the precision of the float setpoint (equality remains CV).
        if(fabs(i)>r.compliance && fabs(i)-r.compliance>r.compliance*FLT_EPSILON) {i=copysign(r.compliance,i);u=(i+injection)*_settings.resistance;mode=Regulation::CC;}
    }
    if(u==0) u=0;
    if(i==0) i=0; // Avoid displaying negative zero for zero external injection.
    const double internalVoltage=u; // Electrical state is independent of ADC noise.
    // Measurement noise follows the ideal source/compliance model. Zero stays zero.
    u*=NoiseFactor(now,0xa511e9b3u);
    i*=NoiseFactor(now,0x63d83595u);
    if(!isfinite(u) || !isfinite(i) || fabs(u)>FLT_MAX || fabs(i)>FLT_MAX || fabs(u*i)>FLT_MAX) {
        result.Fault=Error::NumericOverflow;return true;
    }
    _internalVoltage=internalVoltage;_internalTimeMs=now;
    result=MakeMeasurement(now,static_cast<float>(u),static_cast<float>(i));
    result.Mode=mode;result.Flags=OutputOn;
    if(fabsf(result.Voltage)>r.voltageRange) result.Flags|=VoltageOverrange;
    if(fabsf(result.Current)>r.currentRange) result.Flags|=CurrentOverrange;
    return true;
}
}
