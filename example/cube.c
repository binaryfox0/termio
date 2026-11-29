#include <stdbool.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#include <errno.h>

#include <termio/termio.h>
#include <fatmap/fatmap.h>

#define FRAME_INTERVAL_NS 16666667L

static const fm3d_vertex vertices[] =
{
    /* Front (+Z) */
    { -1, -1,  1,  0, 0, 1, 0, 0, FM_RGB(  0,   0, 255) },
    {  1, -1,  1,  0, 0, 1, 0, 0, FM_RGB(255,   0, 255) },
    {  1,  1,  1,  0, 0, 1, 0, 0, FM_RGB(255, 255, 255) },
    { -1,  1,  1,  0, 0, 1, 0, 0, FM_RGB(  0, 255, 255) },

    /* Back (-Z) */
    { -1, -1, -1,  0, 0,-1, 0, 0, FM_RGB(  0,   0,   0) },
    {  1, -1, -1,  0, 0,-1, 0, 0, FM_RGB(255,   0,   0) },
    {  1,  1, -1,  0, 0,-1, 0, 0, FM_RGB(255, 255,   0) },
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

typedef struct camera
{
    fm_vec3 position;
    float yaw;
    float pitch;
} camera_t;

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

static void camera_handle_key(camera_t *camera, termio_key_t key, float delta_time)
{
    const float move_speed = 3.0f;
    const float turn_speed = fm_radians(90.0f);
    float move = move_speed * delta_time;
    float turn = turn_speed * delta_time;
    fm_vec3 forward;
    fm_vec3 right;

    forward = fm_v3(cosf(camera->yaw), 0.0f, sinf(camera->yaw));
    right = fm_v3(-sinf(camera->yaw), 0.0f, cosf(camera->yaw));

    switch(key)
    {
        case TERMIO_KEY_W:
            camera->position = fm_v3_add(
                camera->position,
                fm_v3_scale(forward, move)
            );
            break;

        case TERMIO_KEY_S:
            camera->position = fm_v3_sub(
                camera->position,
                fm_v3_scale(forward, move)
            );
            break;

        case TERMIO_KEY_A:
            camera->position = fm_v3_sub(
                camera->position,
                fm_v3_scale(right, move)
            );
            break;

        case TERMIO_KEY_D:
            camera->position = fm_v3_add(
                camera->position,
                fm_v3_scale(right, move)
            );
            break;

        case TERMIO_KEY_Q:
            camera->position.y -= move;
            break;

        case TERMIO_KEY_E:
            camera->position.y += move;
            break;

        /* Rotate camera horizontally. */
        case TERMIO_KEY_LEFT:
            camera->yaw -= turn;
            break;

        case TERMIO_KEY_RIGHT:
            camera->yaw += turn;
            break;

        /* Rotate camera vertically. */
        case TERMIO_KEY_UP:
            camera->pitch += turn;
            break;

        case TERMIO_KEY_DOWN:
            camera->pitch -= turn;
            break;

        default:
            break;
    }

    camera->pitch = fm_clampf(
        camera->pitch,
        fm_radians(-89.0f),
        fm_radians(89.0f)
    );
}

static fm_mat4 camera_view(const camera_t *camera)
{
    fm_vec3 forward;

    forward = fm_v3(
        cosf(camera->yaw) * cosf(camera->pitch),
        sinf(camera->pitch),
        sinf(camera->yaw) * cosf(camera->pitch)
    );

    return fm_lookat(
        camera->position,
        fm_v3_add(camera->position, forward),
        fm_v3(0.0f, 1.0f, 0.0f)
    );
}

static void frame_limit(const struct timespec *frame_start)
{
    struct timespec deadline = *frame_start;
    int result = 0;

    deadline.tv_nsec += FRAME_INTERVAL_NS;

    if(deadline.tv_nsec >= 1000000000L)
    {
        deadline.tv_sec++;
        deadline.tv_nsec -= 1000000000L;
    }

    do
    {
        result = clock_nanosleep(
            CLOCK_MONOTONIC,
            TIMER_ABSTIME,
            &deadline,
            NULL
        );
    }
    while(result == EINTR);
}

int main(void)
{
    termio_error_t err = TERMIO_ERR_OK;
    camera_t camera = {0};
    uint32_t width = 0;
    uint32_t height = 0;
    fm_swapchain *swapchain = NULL;
    fm3d_ctx *ctx = NULL;
    fm_mat4 projection = {0};
    fm_mat4 view = {0};
    fm_mat4 model = {0};
    fm_surface *frame = NULL;
    termio_renderer_t *renderer = NULL;
    struct timespec previous_time = {0};
    struct timespec current_time = {0};
    float delta_time = 0.0f;
    float angle_x = 0.0f;
    float angle_y = 0.0f;
    float angle_z = 0.0f;
    bool running = true;

    err = termio_init(NULL);
    if(err != TERMIO_ERR_OK)
        return 1;

    termio_set_render_mode(TERMIO_RENDER_MODE_NORMAL);
    err = termio_get_fit_size(&width, &height);
    if(err != TERMIO_ERR_OK)
        goto cleanup;

    swapchain = fm_swapchain_create(width, height, 2, 1);
    ctx = fm3d_create();

    camera.position = fm_v3(0.0f, 0.0f, 5.0f);
    camera.yaw = fm_radians(-90.0f);

    projection = fm_perspective(
            fm_radians(60.0f),
            (float)width / height,
            0.1f,
            100.0f);

    view = camera_view(&camera);

    fm3d_set_projection(ctx, &projection);
    fm3d_set_view(ctx, &view);

    fm3d_set_cull(ctx, FM3D_CULL_NONE, FM3D_FRONT_CCW);
    fm3d_set_depth_test(ctx, FM3D_LESS, 1);

    frame = fm_swapchain_present(swapchain);

    err = termio_renderer_create(
            &renderer,
            frame->data,
            width,
            height,
            frame->stride,
            TERMIO_PIXEL_FORMAT_BGRA32);
    if(err != TERMIO_ERR_OK)
        goto cleanup;

    clock_gettime(CLOCK_MONOTONIC, &previous_time);
    while(running)
    {
        termio_event_t event = {0};

        clock_gettime(CLOCK_MONOTONIC, &current_time);
        delta_time = (float)(
            (current_time.tv_sec - previous_time.tv_sec) +
            (current_time.tv_nsec - previous_time.tv_nsec) * 1e-9
        );

        previous_time = current_time;
        delta_time = fm_clampf(delta_time, 0.0f, 0.1f);

        while(termio_event_poll(&event) == TERMIO_ERR_OK)
        {
            switch(event.type)
            {
                case TERMIO_EVENT_QUIT:
                    running = false;
                    break;

                case TERMIO_EVENT_KEY:
                    camera_handle_key(&camera, event.key.key, delta_time);
                    break;

                default:
                    break;
            }
        }

        if(!running)
            break;

        angle_x += 0.6f * delta_time;
        angle_y += 0.9f * delta_time;
        angle_z += 1.2f * delta_time;

        view = camera_view(&camera);
        model = cube_model(angle_x, angle_y, angle_z);

        fm3d_set_view(ctx, &view);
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

        frame_limit(&current_time);
    }

cleanup:
    termio_renderer_destroy(&renderer);
    fm3d_destroy(ctx);
    fm_swapchain_destroy(swapchain);
    termio_quit();

    return err != TERMIO_ERR_OK;
}
