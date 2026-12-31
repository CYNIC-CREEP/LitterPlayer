#version 440
layout(location=0) in vec2 qt_TexCoord0;
layout(location=0) out vec4 fragColor;
layout(std140,binding=0) uniform U {
    mat4 qt_Matrix;
    float qt_Opacity;
    vec2 sizePx;
    float heat;
    float whole;
    float wave;
    float spin;
    vec2 shift;
    vec2 pivot;
};
layout(binding=1) uniform sampler2D source;
layout(binding=2) uniform sampler2D second;
void main() {
    vec2 p=(qt_TexCoord0-.5)*(sizePx+8.)/sizePx+.5;
    float c=cos(spin),s=sin(spin);
    vec2 local=mat2(c,-s,s,c)*(p-pivot-shift/24.)+pivot;
    // Motion brightens just the antialiased edge. Even when idle, each
    // opaque pixel on either plane remains white on every video background.
    float a=texture(source,mix(p,local,whole)).a;
    float b=texture(second,local).a;
    float cover=a+b-a*b;
    float phase=(p.x+.28*p.y)-mix(-.35,1.6,heat);
    float gleam=exp(-phase*phase*15.);
    cover+=cover*(1.-cover)*(.55*gleam+.24*wave);
    fragColor=vec4(cover)*qt_Opacity;
}
