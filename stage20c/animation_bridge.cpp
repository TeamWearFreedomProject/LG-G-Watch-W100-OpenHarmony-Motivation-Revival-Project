#include <cstdio>
#include <cstdint>
#include "animator/easing_equation.h"
using OHOS::EasingEquation;
extern "C" int oh_easing_selftest(void) {
    std::puts("UPSTREAM_COMPONENT=arkui_ui_lite/EasingEquation");
    std::puts("UPSTREAM_UI_COMMIT=fda9b0f297e61178cc875761fbcfdd65d88b3166");
    std::puts("UPSTREAM_GFX_COMMIT=10ce5a6b980839933ebae92a1d65876172b1a18a");
    int last=-1;
    for (int t=0;t<=1000;t+=10) {
        int p=EasingEquation::CubicEaseInOut(0,1000,t,1000);
        if(p<last||p<0||p>1000||(t==0&&p!=0)||(t==1000&&p!=1000)||(t==500&&p!=500)) {
            std::printf("OH_EASING=FAIL t=%d p=%d\n",t,p);return 1;
        }
        last=p;
        if(t%250==0)std::printf("OH_EASING_SAMPLE=%d,%d\n",t,p);
    }
    std::puts("OH_EASING=PASS");return 0;
}
extern "C" float oh_animation_offset(int frame) {
    unsigned t=(frame%120)*1000/60;
    if(t>1000)t=2000-t;
    return 0.55f*EasingEquation::CubicEaseInOut(0,1000,t,1000)/1000.0f;
}
