#include <stdbool.h>

#include <termio/termio.h>
#include <fatmap/fatmap.h>

static const fm3d_vertex vertices[] =
{
    /* Front */
    { -1, -1,  1,  0, 0, 1, 0, 0, FM_RGB(255,   0,   0) },
    {  1, -1,  1,  0, 0, 1, 0, 0, FM_RGB(255,   0,   0) },
    {  1,  1,  1,  0, 0, 1, 0, 0, FM_RGB(255,   0,   0) },
    { -1,  1,  1,  0, 0, 1, 0, 0, FM_RGB(255,   0,   0) },

    /* Back */
    { -1, -1, -1,  0, 0,-1, 0, 0, FM_RGB(  0, 255,   0) },
    {  1, -1, -1,  0, 0,-1, 0, 0, FM_RGB(  0, 255,   0) },
    {  1,  1, -1,  0, 0,-1, 0, 0, FM_RGB(  0, 255,   0) },
    { -1,  1, -1,  0, 0,-1, 0, 0, FM_RGB(  0, 255,   0) },
};

static const uint32_t indices[] =
{
    /* Front */
    0, 1, 2, 0, 2, 3,
    /* Back */
    5, 4, 7, 5, 7, 6,
    /* Left */
    4, 0, 3, 4, 3, 7,
    /* Right */
    1, 5, 6, 1, 6, 2,
    /* Top */
    3, 2, 6, 3, 6, 7,
    /* Bottom */
    4, 5, 1, 4, 1, 0
};

static fm_mat4 cube_model(float x, float y, float z)
{
    fm_mat4 identity;
    fm_mat4 rx;
    fm_mat4 ry;
    fm_mat4 rz;
    fm_mat4 model;

    identity = fm_mat4_identity();

    rx = fm_rotate(identity, x, fm_v3(1, 0, 0));
    ry = fm_rotate(identity, y, fm_v3(0, 1, 0));
    rz = fm_rotate(identity, z, fm_v3(0, 0, 1));

    model = fm_mat4_mul(ry, rx);
    model = fm_mat4_mul(rz, model);

    return model;
}

int main(void)
{
    termio_renderer_config_t config = {0};
    uint32_t width = 0;
    uint32_t height = 0;
    fm_swapchain* swapchain;
    fm3d_ctx* ctx;
    fm_mat4 projection;
    fm_mat4 view;
    fm_mat4 model;
    fm_surface* frame = NULL;
    termio_renderer_t *renderer = NULL;
    float angle_x = 0.0f;
    float angle_y = 0.0f;
    float angle_z = 0.0f;

    config = termio_renderer_config_default();
    termio_get_fit_size(&config, &width, &height);

    swapchain = fm_swapchain_create(width, height, 2, 1);
    ctx = fm3d_create();

    projection = fm_perspective(
        fm_radians(60.0f),
        (float)width / height,
        0.1f,
        100.0f);

    view = fm_lookat(
        fm_v3(0.0f, 0.0f, 5.0f),
        fm_v3(0.0f, 0.0f, 0.0f),
        fm_v3(0.0f, 1.0f, 0.0f)
    );

    fm3d_set_projection(ctx, &projection);
    fm3d_set_view(ctx, &view);

    fm3d_set_cull(ctx, FM3D_CULL_NONE, FM3D_FRONT_CCW);
    fm3d_set_depth_test(ctx, FM3D_LESS, 1);
        
    frame = fm_swapchain_present(swapchain);
    termio_renderer_create(
            &renderer,
            frame->data,
            width, height,
            frame->stride,
            TERMIO_PIXEL_FORMAT_BGRA32,
            &config);

    for(;;)
    {
        angle_x += 0.010f;
        angle_y += 0.015f;
        angle_z += 0.020f;

        model = cube_model(angle_x, angle_y, angle_z);
        fm3d_set_model(ctx, &model);

        fm3d_set_target(
            ctx,
            fm_swapchain_back(swapchain),
            fm_swapchain_depth(swapchain)
        );

        fm3d_clear_color(ctx, FM_RGB(20, 20, 28));
        fm3d_clear_depth(ctx, 1.0f);

        fm3d_draw_indexed(
            ctx,
            vertices,
            (int)(sizeof(vertices) / sizeof(vertices[0])),
            indices,
            (int)(sizeof(indices) / sizeof(indices[0]))
        );

        frame = fm_swapchain_present(swapchain);
        termio_renderer_render(renderer);
    }

    termio_renderer_destroy(&renderer);
    fm3d_destroy(ctx);
    fm_swapchain_destroy(swapchain);

    return 0;
}
