#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#include <errno.h>
#include <limits.h>

#include <termio/termio.h>
#include <fatmap/fatmap.h>
#include "font.h"
#include "common.h"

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
    fm_mat4 identity = fm_mat4_identity();
    fm_mat4 rx = fm_rotate(identity, x, fm_v3(1, 0, 0));
    fm_mat4 ry = fm_rotate(identity, y, fm_v3(0, 1, 0));
    fm_mat4 rz = fm_rotate(identity, z, fm_v3(0, 0, 1));
    fm_mat4 model = fm_mat4_mul(ry, rx);

    return fm_mat4_mul(rz, model);
}

static void camera_handle_key(
        camera_t *camera,
        const termio_keyboard_event_t *event,
        float delta_time,
        bool *running)
{
    const float move = 3.0f * delta_time;
    termio_key_t key = event->key;
    const float turn = fm_radians(90.0f) * delta_time;
    fm_vec3 forward = fm_v3(cosf(camera->yaw), 0.0f, sinf(camera->yaw));
    fm_vec3 right = fm_v3(-sinf(camera->yaw), 0.0f, cosf(camera->yaw));

    switch(key)
    {
        case TERMIO_KEY_W:
            camera->position = fm_v3_add(
                    camera->position,
                    fm_v3_scale(forward, move));
            break;

        case TERMIO_KEY_S:
            camera->position = fm_v3_sub(
                    camera->position,
                    fm_v3_scale(forward, move));
            break;

        case TERMIO_KEY_A:
            camera->position = fm_v3_sub(
                    camera->position,
                    fm_v3_scale(right, move));
            break;

        case TERMIO_KEY_D:
            camera->position = fm_v3_add(
                    camera->position,
                    fm_v3_scale(right, move));
            break;

        case TERMIO_KEY_Q:
            camera->position.y -= move;
            break;

        case TERMIO_KEY_E:
            camera->position.y += move;
            break;

        case TERMIO_KEY_LEFT:
            camera->yaw -= turn;
            break;

        case TERMIO_KEY_RIGHT:
            camera->yaw += turn;
            break;

        case TERMIO_KEY_UP:
            camera->pitch += turn;
            break;

        case TERMIO_KEY_DOWN:
            camera->pitch -= turn;
            break;

        default:
            common_handle_key(event, running);
            break;
    }

    camera->pitch = fm_clampf(
            camera->pitch,
            fm_radians(-89.0f),
            fm_radians(89.0f));
}

static fm_mat4 camera_view(const camera_t *camera)
{
    fm_vec3 forward = fm_v3(
            cosf(camera->yaw) * cosf(camera->pitch),
            sinf(camera->pitch),
            sinf(camera->yaw) * cosf(camera->pitch));

    return fm_lookat(
            camera->position,
            fm_v3_add(camera->position, forward),
            fm_v3(0.0f, 1.0f, 0.0f));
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
                NULL);
    }
    while(result == EINTR);
}

int main(int argc, char **argv)
{
    common_args_t args = {0};
    termio_error_t err = TERMIO_ERR_OK;
    termio_config_t config = {0};
    camera_t camera = {0};
    uint32_t width = 0, height = 0;
    fm_surface *frame = NULL, *depth = NULL;
    fm2d_ctx *ctx2d = NULL;
    fm3d_ctx *ctx3d = NULL;
    fm_mat4 projection = {0}, view = {0}, model = {0};
    termio_renderer_t *renderer = NULL;
    struct timespec previous_time = {0}, current_time = {0};
    float delta_time = 0.0f, fps = 0.0f;
    float angle_x = 0.0f, angle_y = 0.0f, angle_z = 0.0f;
    char text[64] = {0};
    bool running = true;
    int result = 1;

    if(!common_args_parse(argc, argv, NULL, 0, &args))
        return 1;

    err = termio_init(NULL);
    if(err != TERMIO_ERR_OK)
        goto cleanup;

    common_args_pre_apply(&args);
    err = termio_get_fit_size(&width, &height);
    if(err != TERMIO_ERR_OK || !width || !height ||
       width > INT_MAX || height > INT_MAX)
        goto cleanup;

    frame = fm_surface_create((int)width, (int)height, FM_FORMAT_ARGB32);
    depth = fm_surface_create((int)width, (int)height, FM_FORMAT_D32F);
    ctx3d = fm3d_create();

    if(!frame || !depth || !ctx3d)
        goto cleanup;

    ctx2d = fm2d_create(frame);
    if(!ctx2d)
        goto cleanup;

    camera.position = fm_v3(0.0f, 0.0f, 5.0f);
    camera.yaw = fm_radians(-90.0f);

    projection = fm_perspective(
            fm_radians(60.0f),
            (float)width / (float)height,
            0.1f,
            100.0f);

    fm3d_set_target(ctx3d, frame, depth);
    fm3d_set_projection(ctx3d, &projection);
    fm3d_set_cull(ctx3d, FM3D_CULL_NONE, FM3D_FRONT_CCW);
    fm3d_set_depth_test(ctx3d, FM3D_LESS, 1);

    fm2d_set_fill_color(ctx2d, FM_RGB(255, 255, 255));

    err = termio_renderer_create(
            &renderer,
            frame->data,
            width,
            height,
            (size_t)frame->stride,
            TERMIO_PIXEL_FORMAT_BGRA32);
    if(err != TERMIO_ERR_OK)
        goto cleanup;

    common_args_post_apply(&args, renderer);

    result = 0;
    clock_gettime(CLOCK_MONOTONIC, &previous_time);

    while(running)
    {
        termio_event_t event = {0};

        clock_gettime(CLOCK_MONOTONIC, &current_time);
        delta_time = (float)(
            (double)(current_time.tv_sec - previous_time.tv_sec) +
            (double)(current_time.tv_nsec - previous_time.tv_nsec) * 1e-9
        );

        previous_time = current_time;
        fps = delta_time > 0.0f ? 1.0f / delta_time : 0.0f;
        delta_time = fm_clampf(delta_time, 0.0f, 0.1f);

        while(termio_event_poll(&event) == TERMIO_ERR_OK)
        {
            switch(event.type)
            {
                case TERMIO_EVENT_QUIT:
                    running = false;
                    break;

                case TERMIO_EVENT_KEY:
                    camera_handle_key(&camera, &event.key, delta_time, &running);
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

        fm3d_set_view(ctx3d, &view);
        fm3d_set_model(ctx3d, &model);
        fm3d_clear_color(ctx3d, FM_RGB(20, 20, 28));
        fm3d_clear_depth(ctx3d, 1.0f);

        fm3d_draw_indexed(
                ctx3d,
                vertices,
                (int)(sizeof(vertices) / sizeof(vertices[0])),
                indices,
                (int)(sizeof(indices) / sizeof(indices[0])));

        /* FPS */
        snprintf(text, sizeof(text), "FPS: %.2f", (double)fps);
        font_render_text(ctx2d, 0, 0, text);

        /* Camera position */
        snprintf(
                text, sizeof(text),
                "X:%.1f Y:%.1f Z:%.1f",
                (double)camera.position.x,
                (double)camera.position.y,
                (double)camera.position.z);
        font_render_text(
                ctx2d, 0.0f,
                height >= FONT_HEIGHT ? (float)(height - FONT_HEIGHT * 2) : 0.0f,
                text);

        /* Camera orientation */
        snprintf(
                text, sizeof(text),
                "P:%.1f Y:%.1f",
                (double)(camera.pitch * 57.2957795f),
                (double)(camera.yaw * 57.2957795f));
        font_render_text(
                ctx2d, 0.0f,
                height >= FONT_HEIGHT * 2 ? (float)(height - FONT_HEIGHT) : 0.0f,
                text);

        termio_renderer_render(renderer);
        frame_limit(&current_time);
    }

cleanup:
    termio_renderer_destroy(&renderer);
    fm2d_destroy(ctx2d);
    fm3d_destroy(ctx3d);
    fm_surface_destroy(depth);
    fm_surface_destroy(frame);
    termio_quit();
    common_args_destroy(&args);

    return result;
}