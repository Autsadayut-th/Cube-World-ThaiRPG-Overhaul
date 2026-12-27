#pragma once
// Shared by Direct3D and the input path before the first frame is presented.
static float panelScale(float width,float height,int pw,int ph,int modal){
    float sx=(width-8.f)/pw,sy=(height-8.f)/ph;
    float fit=sx<sy?sx:sy;
    float preferred=modal?1.f:height>=2000?2.f:height>=1400?1.5f:height>=1200?1.25f:1.f;
    return fit<preferred?fit:preferred;
}
