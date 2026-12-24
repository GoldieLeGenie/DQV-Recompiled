#pragma once

// OpenGL 3.3 shader sources embedded in the game executable.
namespace pc::shaders {
inline constexpr char sceneVertex[] = R"(#version 330 core
layout(location=0) in vec4 aPosition;
layout(location=1) in vec4 aColor;
layout(location=2) in vec4 aTexture;
layout(location=3) in uvec4 aParams;
layout(location=4) in vec4 aClip;
layout(location=5) in vec4 aRect;
layout(location=6) in vec4 aFromPosition;
layout(location=7) in vec4 aFromClip;
uniform float uAlpha; // of the way from the From places (1: the frame itself)
out vec3 vColor;
out vec2 vUv;
flat out vec2 vSize;
flat out uvec4 vParams;
flat out vec4 vRect;
out float vW;
void main() {
    vec4 position=uAlpha>=1.0?aPosition:mix(aFromPosition,aPosition,uAlpha);
    vec4 clip=uAlpha>=1.0?aClip:mix(aFromClip,aClip,uAlpha);
    gl_Position=position;vColor=aColor.rgb;vUv=aTexture.xy;vSize=aTexture.zw;vParams=aParams;vW=position.w;vRect=aRect;
    // The DS screen's own edges, for overlays placed inside a larger target.
    gl_ClipDistance[0]=clip.x;gl_ClipDistance[1]=clip.y;gl_ClipDistance[2]=clip.z;gl_ClipDistance[3]=clip.w;
})";
// DS 3D pixel pipeline: vertex colour, texture blend modes, toon/highlight,
// alpha test. Colour channels are in the hardware's 0..63 range until output.
inline constexpr char sceneFragment[] = R"(#version 330 core
in vec3 vColor;
in vec2 vUv;
flat in vec2 vSize;
flat in uvec4 vParams;
flat in vec4 vRect;
in float vW;
uniform sampler2D uTexture;
uniform int uControl;
uniform float uAlphaReference;
uniform vec3 uToon[32];
uniform int uWBuffer;
uniform int uPass;
layout(location=0) out vec4 oColor;
layout(location=1) out vec4 oAttributes;
void main() {
    uint attributes=vParams.x,flags=vParams.z;
    uint mode=(attributes>>4)&3u;
    float alpha=float((attributes>>16)&31u);
    vec3 color=clamp(vColor*63.0,0.0,63.0),highlight=vec3(0.0);
    // Screen pixels per texel, for crisp pictures (taken here, in uniform control flow).
    vec2 texelSize=vec2(textureSize(uTexture,0));
    vec2 texelStep=fwidth(vUv/vSize*texelSize);
    if(mode==2u) {
        vec3 shade=uToon[min(31,int(color.r)>>1)];
        if((uControl&2)!=0) {color=vec3(color.r);highlight=shade;} else color=shade;
    }
    if((flags&1u)!=0u) {
        vec2 uv=vUv;
        if((flags&4u)!=0u) {
            // A part cut from a sheet (monster sprites): filtering stays inside
            // its own texels, half an upscaled texel from its edges, or the
            // neighbouring picture's transparent border opens a seam.
            vec2 inset=0.5*vSize/vec2(textureSize(uTexture,0));
            uv=clamp(uv,min(vRect.xy+inset,vRect.zw),max(vRect.zw-inset,vRect.xy));
        }
        if((flags&8u)!=0u) {
            // Crisp pixel art (2D maps, sprites) at any scale, the field's zoom
            // included: square texels, only their edges blended over one screen
            // pixel (nearest sampling would drop or double texels unevenly).
            vec2 p=uv/vSize*texelSize,centre=floor(p+0.5);
            p=centre+clamp((p-centre)/max(texelStep,vec2(1e-4)),-0.5,0.5);
            uv=p/texelSize*vSize;
        }
        // Sheet parts read the full-size texels: smaller mipmap levels mix in
        // the neighbouring pictures of the sheet.
        vec4 texel=(flags&12u)!=0u?textureLod(uTexture,uv/vSize,0.0):texture(uTexture,uv/vSize);
        if((flags&4u)!=0u) {
            // A part's outline follows its own texels exactly: filtering would
            // blend in the transparent texels beside a seam between two parts
            // and open a line there (enlarged monsters). Colours stay filtered.
            ivec2 size=textureSize(uTexture,0);
            vec4 sharp=texelFetch(uTexture,clamp(ivec2(floor(uv/vSize*vec2(size))),ivec2(0),size-1),0);
            vec3 colour=texel.a>0.01?texel.rgb/texel.a:(sharp.a>0.0?sharp.rgb/sharp.a:vec3(0.0));
            texel=vec4(colour*sharp.a,sharp.a);
        }
        float textureAlpha=texel.a*31.0;
        vec3 textureColor=texel.a>0.0?texel.rgb/texel.a*63.0:vec3(0.0);
        if(mode==1u) color=mix(color,textureColor,clamp(textureAlpha/31.0,0.0,1.0));
        else {
            color=((textureColor+1.0)*(color+1.0)-1.0)/64.0;
            // GX uses integer modulation. A transparent texel must never write
            // colour, depth or stencil, even on a translucent polygon.
            alpha=floor(((floor(textureAlpha+0.5)+1.0)*(alpha+1.0)-1.0)/32.0);
        }
    }
    color=min(color+highlight,vec3(63.0));
    if((flags&2u)!=0u) {if(alpha<15.5) discard;alpha=31.0;}
    if(alpha<0.5) discard;
    if((uControl&4)!=0 && alpha<=uAlphaReference) discard;
    float a=clamp(alpha/31.0,0.0,1.0);
    oColor=vec4(color/63.0*a,a);
    bool fog=((attributes>>15)&1u)!=0u;
    if(uPass==0) oAttributes=vec4(fog?1.0:0.0,float((attributes>>24)&63u)/63.0,0.0,1.0);
    else oAttributes=vec4(0.0,0.0,0.0,fog?0.0:1.0);
    // Hardware Z is (z+1)*0x7fffff: the far plane stays below the 0xffffff clear depth.
    float depth=uWBuffer!=0?clamp(vW*4096.0/16777215.0,0.0,1.0):gl_FragCoord.z*(16777214.0/16777215.0);
    if(((attributes>>14)&1u)!=0u) depth-=512.0/16777215.0;
    gl_FragDepth=depth;
})";
inline constexpr char fullscreenVertex[] = R"(#version 330 core
out vec2 vPosition;
void main() {
    vec2 corner=vec2(float(gl_VertexID&1),float((gl_VertexID>>1)&1));
    vPosition=corner;gl_Position=vec4(corner*2.0-1.0,0.0,1.0);
})";
// Two fog settings (lower and upper part of the target) blended over a band,
// for the unified two-screen picture; both are equal otherwise.
inline constexpr char fogFragment[] = R"(#version 330 core
uniform sampler2D uColor;
uniform sampler2D uDepth;
uniform sampler2D uAttributes;
uniform int uEnabled[2];
uniform int uAlphaOnly[2];
uniform vec4 uFogColor[2];
uniform float uFogTable[64];
uniform float uFogOffset[2];
uniform float uFogStep[2];
uniform float uSplit;
uniform float uBand;
out vec4 oColor;
vec4 fog(int i,vec4 color,float depth) {
    if(uEnabled[i]==0) return color;
    float position=uFogStep[i]>0.0?(depth-uFogOffset[i])/uFogStep[i]-1.0:(depth>uFogOffset[i]?31.0:0.0);
    position=clamp(position,0.0,31.0);
    int low=int(position),high=min(31,low+1);
    float density=mix(uFogTable[i*32+low],uFogTable[i*32+high],position-float(low))/128.0;
    vec4 straight=color.a>0.0?vec4(color.rgb/color.a,color.a):vec4(0.0);
    if(uAlphaOnly[i]!=0) straight.a=mix(straight.a,uFogColor[i].a,density);
    else straight=mix(straight,uFogColor[i],density);
    return vec4(straight.rgb*straight.a,straight.a);
}
void main() {
    ivec2 p=ivec2(gl_FragCoord.xy);
    vec4 color=texelFetch(uColor,p,0);
    if(texelFetch(uAttributes,p,0).r>0.5) {
        float depth=texelFetch(uDepth,p,0).r*16777215.0/512.0;
        float upper=uBand>0.0?smoothstep(uSplit-uBand,uSplit+uBand,gl_FragCoord.y):step(uSplit,gl_FragCoord.y);
        color=mix(fog(0,color,depth),fog(1,color,depth),upper);
    }
    oColor=color;
})";
// Interface pictures (premultiplied) placed over the presented frame.
inline constexpr char overlayVertex[] = R"(#version 330 core
uniform vec4 uRect;
out vec2 vPosition;
void main() {
    vec2 corner=vec2(float(gl_VertexID&1),float((gl_VertexID>>1)&1));
    vPosition=vec2(corner.x,1.0-corner.y);
    gl_Position=vec4(mix(uRect.xy,uRect.zw,corner),0.0,1.0);
})";
inline constexpr char overlayFragment[] = R"(#version 330 core
in vec2 vPosition;
uniform sampler2D uPicture;
out vec4 oColor;
void main() {oColor=texture(uPicture,vPosition);})";
inline constexpr char reduceFragment[] = R"(#version 330 core
uniform sampler2D uSource;
uniform vec2 uOrigin;
uniform vec2 uScale;
out vec4 oColor;
void main() {
    vec2 origin=uOrigin+floor(gl_FragCoord.xy)*uScale;
    vec4 sum=vec4(0.0);
    for(int y=0;y<4;++y) for(int x=0;x<4;++x) sum+=texture(uSource,(origin+(vec2(x,y)+0.5)*uScale/4.0)/vec2(textureSize(uSource,0)));
    oColor=sum/16.0;
})";
// Final picture: per-pixel DS composition recipes (see Display) applied to
// the high-resolution 3D layer, then master brightness.
inline constexpr char composeFragment[] = R"(#version 330 core
in vec2 vPosition;
uniform sampler2D uRecipe0;
uniform sampler2D uRecipe1;
uniform sampler2D uRecipe2;
uniform sampler2D uRecipe3;
uniform sampler2D uHdAtlas;
uniform sampler2D uThree0;
uniform sampler2D uThree1;
uniform isampler2D uSideColumns;
uniform vec2 uCanvas;
uniform vec4 uThreeRect0;
uniform vec4 uThreeRect1;
uniform int uSides;
uniform int uBackdrop3D;
uniform vec4 uInset;
uniform int uPlaced;
uniform float uTopScale;
uniform int uBand;
uniform float uInsetAlpha;
uniform vec4 uScreen0;
uniform vec4 uScreen1;
uniform int uThreeScreenRow;
uniform float uScale;
out vec4 oColor;
vec4 three;
vec3 brightness(vec3 color,float code) {
    int value=int(code*255.0+0.5),mode=value>>5;
    float amount=float(value&31)/16.0;
    if(mode==1) return color+(1.0-color)*amount;
    if(mode==2) return color-color*amount;
    return color;
}
// One DS pixel's recipe applied to this fragment's 3D sample.
int rowFirst=0,rowLast=383;
bool insetCell=false;
vec3 pixel(ivec2 cell) {
    bool side=!insetCell&&(cell.x<0||cell.x>255);
    if(side&&uSides==0) return vec3(0.0);
    ivec2 r=ivec2(clamp(cell.x,0,255),clamp(cell.y,rowFirst,rowLast));
    vec4 r0=texelFetch(uRecipe0,r,0);
    int kind=int(r0.a*255.0+0.5);
    vec4 r1,r2;
    if(side&&kind!=1) {
        // Beside the screens: the 3D scene with the effects of the nearest
        // column of the row where it shows directly (2D windows may cover the
        // edge), found once per row and side (GpuRenderer::present).
        int column=texelFetch(uSideColumns,ivec2(cell.x<0?0:1,r.y),0).r;
        if(column>=0) {r.x=column;r0=texelFetch(uRecipe0,r,0);r1=texelFetch(uRecipe1,r,0);r2=texelFetch(uRecipe2,r,0);}
        else {r1=vec4(0.0);r2=vec4(0.0,0.0,0.0,texelFetch(uRecipe2,r,0).a);}
        kind=1;
    } else {r1=texelFetch(uRecipe1,r,0);r2=texelFetch(uRecipe2,r,0);}
    // A screen's bare backdrop lets the 3D scene through (wide battles); that
    // 3D keeps the fades of the screen it comes from.
    if(uBackdrop3D!=0&&kind==0&&(int(r1.a*255.0+0.5)&8)!=0) {
        ivec2 source=ivec2(r.x,uThreeScreenRow);
        kind=1;
        r1=vec4(0.0,0.0,0.0,float(int(texelFetch(uRecipe1,source,0).a*255.0+0.5)&2)/255.0);
        r2=texelFetch(uRecipe2,source,0);r2.rg=vec2(0.0);
    }
    vec3 color=r0.rgb;
    if(kind!=0) {
        int flags=int(r1.a*255.0+0.5);
        vec3 below=r1.rgb;
        vec3 straight=three.a>0.0?three.rgb/three.a:below;
        vec3 over=three.rgb+below*(1.0-three.a);
        float eva=r2.r*255.0/128.0,evb=r2.g*255.0/128.0;
        if(kind==1) {
            if(three.a<0.999) color=(flags&1)!=0?over:straight;
            else color=straight;
            if(three.a>=0.999 && (flags&2)!=0) color=brightness(color,r2.b);
        } else color=min(vec3(1.0),r0.rgb*eva+over*evb);
    }
    return brightness(color,r2.a);
}
// A high-resolution picture over the DS pixel at `cell` (recipe plane 3),
// sampled where this fragment falls in that pixel.
vec3 hdOver(vec3 color,vec2 cell) {
    vec2 at=cell+0.5;
    ivec2 c=ivec2(floor(at));
    if(!insetCell&&(c.x<0||c.x>255)) return color;
    c=ivec2(clamp(c.x,0,255),clamp(c.y,rowFirst,rowLast));
    uvec4 v=uvec4(texelFetch(uRecipe3,c,0)*255.0+0.5);
    uint tag=(v.a<<24)|(v.r<<16)|(v.g<<8)|v.b;
    if(tag==0u) return color;
    uint picture=(tag>>24)-1u;
    vec2 size=vec2(float(((tag>>18)&63u)+1u),float(((tag>>12)&63u)+1u));
    vec2 uv=clamp((vec2(float((tag>>6)&63u),float(tag&63u))+fract(at))/size,vec2(0.5/128.0),vec2(1.0-0.5/128.0));
    vec2 origin=vec2(float(picture%16u),float(picture/16u))*128.0;
    vec4 hd=texture(uHdAtlas,(origin+uv*128.0)/2048.0);
    if(hd.a<=0.0) return color;
    return mix(color,brightness(hd.rgb/hd.a,texelFetch(uRecipe2,c,0).a),hd.a);
}
// Sharp bilinear sampling of the DS pixel grid around `cell`.
vec3 sharp(vec2 cell,float scale) {
    vec2 base=floor(cell),weight=clamp((cell-base-0.5)*scale+0.5,0.0,1.0);
    ivec2 b=ivec2(base);
    // Most fragments lie inside one DS pixel: neighbours only at its borders.
    vec3 top=pixel(b);
    if(weight.x>0.0) top=mix(top,pixel(b+ivec2(1,0)),weight.x);
    if(weight.y>0.0) {
        vec3 bottom=pixel(b+ivec2(0,1));
        if(weight.x>0.0) bottom=mix(bottom,pixel(b+ivec2(1,1)),weight.x);
        top=mix(top,bottom,weight.y);
    }
    return top;
}
void main() {
    vec2 p=vec2(vPosition.x,1.0-vPosition.y)*uCanvas;
    three=vec4(0.0);
    vec2 t=(p-uThreeRect0.xy)/max(uThreeRect0.zw,vec2(1e-6));
    vec2 u=(p-uThreeRect1.xy)/max(uThreeRect1.zw,vec2(1e-6));
    if(uThreeRect0.z>0.0&&all(greaterThanEqual(t,vec2(0.0)))&&all(lessThan(t,vec2(1.0)))) three=texture(uThree0,vec2(t.x,1.0-t.y));
    else if(uThreeRect1.z>0.0&&all(greaterThanEqual(u,vec2(0.0)))&&all(lessThan(u,vec2(1.0)))) three=texture(uThree1,vec2(u.x,1.0-u.y));
    // Sharp bilinear: DS pixels stay square and crisp at any scale, with
    // one presented pixel of blending at their borders.
    vec2 cell=vec2(p.x-(uCanvas.x-256.0)*0.5,p.y)-0.5;
    float scale=uScale;
    bool topCell=false;
    if(uTopScale<1.0&&p.y<192.0) {
        // The smaller top screen at the canvas top; elsewhere the 3D scene.
        vec2 local=(p-vec2((uCanvas.x-256.0*uTopScale)*0.5,0.0))/uTopScale;
        if(all(greaterThanEqual(local,vec2(0.0)))&&all(lessThan(local,vec2(256.0,192.0)))) {cell=local-0.5;scale=uScale*uTopScale;topCell=true;}
        else cell=vec2(-2.0,clamp(local.y,0.0,191.0));
    }
    if(uBand!=0&&!topCell) {
        // The bottom screen's band: its plates above it (recipe rows 384..;
        // only below a smaller top screen) and beside it (rows 448.., left
        // then right), where they are opaque.
        vec2 b=vec2(p.x-(uCanvas.x-256.0)*0.5,p.y-128.0),at=vec2(-1.0);
        int first=0;
        if(b.y>=0.0&&b.y<64.0&&b.x>=0.0&&b.x<256.0) {if(uTopScale<1.0) {at=vec2(b.x,384.0+b.y);first=384;}}
        else if(b.y>=0.0&&b.y<256.0&&b.x>=-128.0&&b.x<0.0) {at=vec2(b.x+128.0,448.0+b.y);first=448;}
        else if(b.y>=0.0&&b.y<256.0&&b.x>=256.0&&b.x<384.0) {at=vec2(b.x-128.0,448.0+b.y);first=448;}
        if(first!=0&&(int(texelFetch(uRecipe1,ivec2(at),0).a*255.0+0.5)&8)==0) {
            cell=at-0.5;rowFirst=first;rowLast=first==384?447:703;
        }
    }
    if(uPlaced!=0) {
        // Each screen in its own rectangle; nothing elsewhere.
        vec2 a=(p-uScreen0.xy)/max(uScreen0.zw,vec2(1e-6)),b=(p-uScreen1.xy)/max(uScreen1.zw,vec2(1e-6));
        int s=-1;vec4 rect;vec2 at;
        if(uScreen0.z>0.0&&all(greaterThanEqual(a,vec2(0.0)))&&all(lessThan(a,vec2(1.0)))) {s=0;rect=uScreen0;at=a;}
        else if(uScreen1.z>0.0&&all(greaterThanEqual(b,vec2(0.0)))&&all(lessThan(b,vec2(1.0)))) {s=1;rect=uScreen1;at=b;}
        if(s<0) {oColor=vec4(0.0,0.0,0.0,1.0);return;}
        cell=at*vec2(256.0,192.0)+vec2(0.0,192.0*float(s))-0.5;scale=uScale*rect.z/256.0;
        rowFirst=192*s;rowLast=rowFirst+191;insetCell=true;
    }
    vec3 color=hdOver(sharp(cell,scale),cell);
    vec2 i=(p-uInset.xy)/max(uInset.zw,vec2(1e-6));
    if(uInset.z>0.0&&uInsetAlpha>0.0&&all(greaterThanEqual(i,vec2(0.0)))&&all(lessThan(i,vec2(1.0)))) {
        // The inset: the top screen at a reduced size, over its own 3D,
        // faded in once its picture is ready.
        three=texture(uThree1,vec2(i.x,1.0-i.y));
        rowFirst=384;rowLast=575;insetCell=true;
        vec2 insetPosition=i*vec2(256.0,192.0)+vec2(0.0,384.0)-0.5;
        color=mix(color,hdOver(sharp(insetPosition,uScale*uInset.z/256.0),insetPosition),uInsetAlpha);
    }
    oColor=vec4(color,1.0);
})";

} // namespace pc::shaders
