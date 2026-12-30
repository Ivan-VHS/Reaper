#include "hyr/hyr_render_plus.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_2d(void) {
    uint32_t pixels[8u * 8u] = {0};
    HyrRenderSurface s = {pixels, sizeof(pixels), 8u, 8u, 8u};
    Hyr2DRect clipped;
    assert(hyr2d_clip_rect(&s, (Hyr2DRect){-2,-1,5,4}, &clipped) == HYR_RENDER_OK);
    assert(clipped.x == 0 && clipped.y == 0 && clipped.width == 3 && clipped.height == 3);
    assert(hyr2d_clear_rect(s, (Hyr2DRect){0,0,8,8}, 0xff000000u) == HYR_RENDER_OK);
    assert(hyr2d_fill_gradient_v(s, (Hyr2DRect){0,0,8,4}, 0xffff0000u, 0xff0000ffu) == HYR_RENDER_OK);
    assert(pixels[0] == 0xffff0000u && pixels[3u*8u] == 0xff0000ffu);
    assert(hyr2d_fill_triangle(s, (Hyr2DPointQ8){0,0}, (Hyr2DPointQ8){7*256,0}, (Hyr2DPointQ8){0,7*256}, 0xff00ff00u) == HYR_RENDER_OK);
    assert(hyr2d_line_aa(s, (Hyr2DPointQ8){0,0}, (Hyr2DPointQ8){7*256,7*256}, 0xffffffffu) == HYR_RENDER_OK);
    {
        uint32_t texels[4] = {0xffff0000u,0xff00ff00u,0xff0000ffu,0xffffffffu};
        uint32_t out[4u * 4u] = {0};
        HyrRenderTexture tex = {texels,sizeof(texels),2u,2u,2u};
        HyrRenderSurface dst = {out,sizeof(out),4u,4u,4u};
        assert(hyr2d_blit_nearest(dst,&tex,(Hyr2DRect){0,0,2,2},(Hyr2DRect){0,0,4,4}) == HYR_RENDER_OK);
        assert(out[0] == 0xffff0000u && out[3] == 0xff00ff00u);
        memset(out,0,sizeof(out));
        assert(hyr2d_blit_bilinear(dst,&tex,(Hyr2DRect){0,0,2,2},(Hyr2DRect){0,0,4,4}) == HYR_RENDER_OK);
        assert(out[5] != 0u);
        memset(out,0,sizeof(out));
        assert(hyr2d_blit_affine(dst,&tex,(Hyr2DRect){0,0,4,4},(Hyr2DAffineQ16){32768,0,0,0,32768,0}) == HYR_RENDER_OK);
        assert(out[0] == 0xffff0000u);
        memset(out,0,sizeof(out));
        assert(hyr2d_nine_slice(dst,&tex,(Hyr2DRect){0,0,2,2},(Hyr2DRect){0,0,4,4},1,1,1,1) == HYR_RENDER_OK);
        assert(out[0] == 0xffff0000u);
        {
            uint32_t small[4] = {0};
            HyrRenderSurface small_s = {small,sizeof(small),1u,1u,1u};
            assert(hyr2d_downsample_box2x(small_s,&tex) == HYR_RENDER_OK);
            assert((small[0] >> 24) == 255u);
        }
        memset(out,0,sizeof(out));
        assert(hyr2d_composite(dst,&tex,(Hyr2DRect){0,0,2,2},0,0,HYR2D_BLEND_SCREEN) == HYR_RENDER_OK);
        {
            uint8_t sdf[4] = {0u,128u,192u,255u};
            assert(hyr2d_draw_sdf(dst,sdf,sizeof(sdf),2u,2u,2u,1,1,128u,64u,0xffffffffu) == HYR_RENDER_OK);
        }
    }
}

static void test_3d(void) {
    float identity[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    float product[16]; Hyr3DVec4 p;
    assert(hyr3d_mat4_multiply(identity,identity,product) == HYR_RENDER_OK);
    assert(hyr3d_mat4_transform(product,(Hyr3DVec4){1,2,3,1},&p) == HYR_RENDER_OK && p.x==1 && p.y==2 && p.z==3 && p.w==1);
    {
        Hyr3DFrustum frustum; int visible = 0;
        assert(hyr3d_frustum_extract(identity,&frustum) == HYR_RENDER_OK);
        assert(hyr3d_aabb_visible(&frustum,(Hyr3DVec3){-0.5f,-0.5f,0.1f},(Hyr3DVec3){0.5f,0.5f,0.9f},&visible) == HYR_RENDER_OK && visible==1);
        assert(hyr3d_aabb_visible(&frustum,(Hyr3DVec3){5,5,5},(Hyr3DVec3){6,6,6},&visible) == HYR_RENDER_OK && visible==0);
    }
    {
        Hyr3DClipVertex tri[3] = {
            {{-2,0,0.5f,1},{0,0,0,1}}, {{0.5f,-0.5f,0.5f,1},{1,0,0,1}}, {{0.5f,0.5f,0.5f,1},{0,1,0,1}}
        }, clipped[HYR3D_CLIP_VERTEX_CAPACITY]; size_t required=0;
        assert(hyr3d_clip_triangle(tri,clipped,HYR3D_CLIP_VERTEX_CAPACITY,&required) == HYR_RENDER_OK);
        assert(required >= 3u && required <= HYR3D_CLIP_VERTEX_CAPACITY);
        assert(hyr3d_clip_triangle(tri,clipped,1u,&required) == HYR_RENDER_BUFFER_SMALL);
    }
    {
        float b[3]={0.5f,0.25f,0.25f}, iw[3]={1.0f,0.5f,0.25f};
        const float attrs[3][4]={{1,0,0,1},{0,1,0,1},{0,0,1,1}}; float out[4];
        assert(hyr3d_perspective_interpolate(b,iw,attrs,out)==HYR_RENDER_OK);
        assert(out[0] > out[1] && out[1] > out[2]);
    }
    {
        uint32_t z[1]={0}; int passed=0;
        assert(hyr3d_depth24_test_and_write(z,1u,0u,0x800000u,&passed)==HYR_RENDER_OK && passed==1);
        assert(hyr3d_depth24_test_and_write(z,1u,0u,0x400000u,&passed)==HYR_RENDER_OK && passed==0);
        assert(hyr3d_depth24_test_and_write(z,1u,0u,0xffffffu,&passed)==HYR_RENDER_OK && passed==1);
    }
    {
        size_t offset=0;
        assert(hyr3d_morton_offset(8u,8u,3u,2u,&offset)==HYR_RENDER_OK && offset < 64u);
        assert(hyr3d_morton_offset(8u,4u,3u,2u,&offset)==HYR_RENDER_INVALID);
    }
    {
        uint32_t color[8u*8u]={0}, depth[8u*8u]={0};
        Hyr3DTarget target={color,depth,sizeof(color),sizeof(depth),8u,8u,8u};
        Hyr3DVertex a={0,0,0x800000u,1.0f,0xffff0000u};
        Hyr3DVertex b={7*256,0,0x800000u,1.0f,0xff00ff00u};
        Hyr3DVertex c={0,7*256,0x800000u,1.0f,0xff0000ffu};
        assert(hyr3d_raster_triangle(target,a,b,c)==HYR_RENDER_OK);
        assert(depth[0] != 0u);
        assert(color[0] != 0u);
    }
    {
        Hyr3DVec3 n,t,b;
        assert(hyr3d_tangent_basis((Hyr3DVec3){0,0,2},(Hyr3DVec3){1,0,0},1,&n,&t,&b)==HYR_RENDER_OK);
        assert(fabsf(n.z-1.0f)<1e-5f && fabsf(t.x-1.0f)<1e-5f && fabsf(b.y-1.0f)<1e-5f);
        Hyr3DVec3 light;
        assert(hyr3d_ggx_lighting(n,(Hyr3DVec3){0,0,1},(Hyr3DVec3){0,0,1},(Hyr3DVec3){0.8f,0.2f,0.1f},0.5f,0.1f,&light)==HYR_RENDER_OK);
        assert(light.x >= 0.0f && light.y >= 0.0f && light.z >= 0.0f);
        uint32_t mapped=0;
        assert(hyr3d_tonemap_aces((Hyr3DVec3){4,1,0.2f},1.0f,&mapped)==HYR_RENDER_OK);
        assert((mapped >> 24) == 255u && ((mapped >> 16) & 255u) > ((mapped >> 8) & 255u));
    }
    {
        uint16_t counts[4]={0}, indices[4u*2u]={0};
        Hyr3DTileBins bins={counts,indices,sizeof(counts),sizeof(indices),2u,2u,2u};
        assert(hyr3d_bin_light_rect(bins,16u,16u,8u,(Hyr2DRect){0,0,16,16},7u)==HYR_RENDER_OK);
        assert(counts[0]==1u && counts[3]==1u && indices[0]==7u);
        assert(hyr3d_bin_light_rect(bins,16u,16u,8u,(Hyr2DRect){0,0,16,16},8u)==HYR_RENDER_OK);
        assert(hyr3d_bin_light_rect(bins,16u,16u,8u,(Hyr2DRect){0,0,16,16},9u)==HYR_RENDER_BUFFER_SMALL);
        assert(counts[0]==2u && counts[3]==2u);
    }
}

int main(void) {
    test_2d(); test_3d();
    puts("HYR extended 2D/3D renderer tests: PASS");
    return 0;
}
