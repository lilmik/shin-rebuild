#pragma once
namespace shin {
// The control atlas encodes rim light, ink, palette plus press depth and coverage
// in RGBA. Sample the current scene only inside that coverage.
inline constexpr char touch_glass_fragment[]=R"glsl(#version 130
uniform sampler2D Texture;
uniform sampler2D Scene;
uniform vec2 SceneScale;
uniform vec2 PadCenter;
uniform vec2 PadScale;
uniform vec2 PadTilt;
in vec4 TEX0;
out vec4 FragColor;
void main(){
    vec2 atlas=TEX0.xy;
    vec2 local=(atlas-PadCenter)*PadScale;
    float pressure=0.0;
    if(max(abs(local.x),abs(local.y))<80.0 && dot(PadTilt,PadTilt)>0.0){
        float tilt=dot(local,PadTilt)/70.0;
        local.y-=tilt*1.2+max(abs(PadTilt.x),abs(PadTilt.y))*0.35;
        local*=1.0+tilt*0.015;
        atlas=PadCenter+local/PadScale;
        if(dot(local,local)>225.0)pressure=clamp(tilt,0.0,1.0);
    }
    vec4 mask=textureLod(Texture,atlas,0.0);
    if(mask.a<0.002)discard;
    if(mask.r<0.002){
        FragColor=vec4(0.04,0.075,0.14,mask.a);
        return;
    }
    vec2 uv=(TEX0.xy-0.5)*SceneScale+0.5;
    vec2 delta=vec2(1.0)/vec2(textureSize(Scene,0));
    vec3 blur=vec3(0.);
    // Rotate the binomial kernel so straight scenery edges fall across
    // different sample positions instead of repeating in five bands.
    mat2 kernel=mat2(1.75,0.76,-0.76,1.75);
    for(int j=-2;j<=2;++j){
        for(int i=-2;i<=2;++i){
            float x=i==0?6.0:(abs(i)==1?4.0:1.0);
            float y=j==0?6.0:(abs(j)==1?4.0:1.0);
            blur+=textureLod(Scene,uv+delta*(kernel*vec2(float(i),float(j))),0.0).rgb*(x*y/256.0);
        }
    }
    float luma=dot(blur,vec3(0.2126,0.7152,0.0722));
    // A translucent blue-grey body, with distinct teal and coral action keys.
    float band=floor((mask.b*255.0+16.0)/96.0);
    float press=clamp((mask.b*255.0-band*96.0)/63.0,0.0,1.0);
    press=max(press,pressure);
    vec3 tint=vec3(0.105,0.20,0.355);
    vec3 ink=vec3(1.0,0.988,0.945);
    float amount=0.46+0.15*luma;
    if(band>1.5){
        tint=vec3(0.74,0.30,0.345);
        ink=vec3(1.0,0.916,0.51);
        amount=0.67;
    }else if(band>0.5){
        tint=vec3(0.16,0.465,0.55);
        ink=vec3(0.62,1.0,0.975);
        amount=0.67;
    }
    vec3 frost=mix(blur,vec3(luma),0.57);
    vec3 glass=mix(frost,tint,amount);
    float relief=mask.r-0.35;
    glass+=vec3(0.84,0.93,1.0)*(0.065+0.065*press);
    glass*=1.0+min(relief,0.0)*0.95;
    glass=mix(glass,mix(ink,vec3(1.0),0.52),max(relief,0.0)*0.84);
    vec2 px=1.0/vec2(textureSize(Texture,0));
    vec2 shadow=atlas-vec2(0.0,1.25)*px;
    float shade=textureLod(Texture,shadow,0.0).g*0.5;
    shade+=textureLod(Texture,shadow+vec2(px.x,0.0),0.0).g*0.25;
    shade+=textureLod(Texture,shadow-vec2(px.x,0.0),0.0).g*0.25;
    glass=mix(glass,vec3(0.04,0.08,0.15),shade*.29);
    vec3 glyph=mix(ink,vec3(1.0,0.98,0.91),smoothstep(0.36,1.0,mask.r));
    glass=mix(glass,glyph,mask.g);
    FragColor=vec4(glass,mask.a);
}
)glsl";
}
