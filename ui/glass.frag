#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform uniformBlock {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 area;
    vec4 sampleBox;
    vec4 pigment;
    float corner;
    float depth;
    float pulse;
    float gleam;
    float margin;
};
layout(binding = 1) uniform sampler2D source;

float rounded(vec2 p, vec2 box,float r) {
    vec2 d=abs(p)-box+r;
    return min(max(d.x,d.y),0.)+length(max(d,vec2(0.)))-r;
}
vec3 videoAt(vec2 uv) {
    if(any(lessThan(uv,vec2(0.))) || any(greaterThan(uv,vec2(1.))))
        return vec3(7.,8.,16.)/255.;
    return texture(source,uv).rgb;
}
vec3 glassSample(vec2 uv,vec2 stepUV) {
    // Blur only the pixels under the floating control. A sheet is more diffuse.
    const float angle=2.3999632;
    float count = depth < .3 ? 24. : 8.;
    vec3 sum=videoAt(uv);
    for(int i=0;i<24;i++){
        if(float(i)>=count) break;
        float k=float(i)+.5;
        vec2 offset=vec2(cos(k*angle),sin(k*angle))*sqrt(k/count);
        sum+=videoAt(uv+offset*stepUV);
    }
    return sum/(count+1.);
}
void main() {
    vec2 halfBox=area*.5;
    vec2 p=(qt_TexCoord0-.5)*(area+2.*margin);
    float r=min(corner,min(halfBox.x,halfBox.y));
    float d=rounded(p,halfBox,r);
    float aa=clamp(fwidth(d)*.56,.29,.8);
    float cover=1.-smoothstep(-aa,aa,d);
    float drop=rounded(p-vec2(0.,1.5),halfBox,r);
    float shadow=.15*(1.-smoothstep(-1.,margin,max(drop,0.)));
    if(d>aa){fragColor=vec4(0.,0.,0.,shadow)*qt_Opacity;return;}

    vec2 dir=p-clamp(p,-halfBox+r,halfBox-r);
    dir/=max(.001,length(dir));
    float inward=max(-d,0.);
    float lens=1.-smoothstep(0.,clamp(r*.56,.01,7.),inward);
    float light=dot(dir,normalize(vec2(-.65+.34*pulse,-.8)));
    // A long glass control has straight edges. Give them a changing incidence
    // angle so only two small regions catch the light, just like a round lens.
    float broad=depth>.65?smoothstep(1.1,2.1,area.x/area.y):0.;
    vec2 q=p/max(halfBox,vec2(1.));
    float roll=1.-smoothstep(0.,clamp(r,.01,10.),inward);
    vec3 rgb=pigment.rgb;
    float a=.35;
    if(depth>0.) {
        vec2 texel=sampleBox.zw/max(area,vec2(1.));
        vec2 shift=dir*lens*lens*(5.5+2.4*pulse+3.*broad)+p*.015;
        shift+=broad*vec2(q.x*roll*3.,q.y*1.35);
        vec2 uv=sampleBox.xy+(.5+.5*p/max(halfBox,vec2(1.)))*sampleBox.zw-shift*texel;
        bool sheet=depth<.3;
        vec3 scene=glassSample(uv,texel*(sheet?14.:2.1+broad*(1.2-1.6*roll)));
        float lum=dot(scene,vec3(.2126,.7152,.0722));
        // Compress highlights monotonically so a bright sky stays brighter
        // than the hills without losing a white label on a light recording.
        float amount=sheet?depth:depth*mix(.98-.68*lum,.98/(1.+1.1*lum),broad);
        rgb=mix(rgb,scene,amount);
        a=sheet?.965:.66;
        // Leave the underlying frosted panel visible through the centre.
        a-=broad*(.12-.18*roll);
    }
    // Transparent centre and two narrow grazing highlights; no metallic bevel.
    float glint=pow(abs(light),5.);
    float reflection=0.;
    if(broad>0.) {
        float sweep=.13*(gleam-.72)+.09*pulse;
        float leading=1.-smoothstep(.0,1.04,length((q-vec2(-.82+sweep,-1.))*vec2(1.2,1.)));
        float trailing=1.-smoothstep(.0,1.03,length((q-vec2(.82+sweep,1.))*vec2(1.35,1.1)));
        reflection=max(leading,.86*trailing);
        glint=mix(glint,max(glint*.68,reflection),broad);
    }
    float hairline=1.-smoothstep(.04,.95,abs(d+.4));
    float spec=hairline*(.085+.39*glint)*(.75+.25*gleam);
    float scatter=.035+.042*gleam+.045*pulse;
    spec+=broad*hairline*(.045+.19*reflection);
    float caustic=broad*(.115*roll*glint+.11*lens*lens*reflection);
    rgb+=vec3(.90,.95,1.)*(scatter+.07*lens*glint+caustic);
    rgb=mix(rgb,vec3(1.),spec);
    a=mix(a,1.,spec);
    fragColor=vec4(clamp(rgb,vec3(0.),vec3(1.))*a*cover,a*cover+shadow*(1.-cover))*qt_Opacity;
}
