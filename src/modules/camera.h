#pragma once
// clang-format off
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "flecs.h"
#include "handmade_math.h"
#include "sokol_app.h"
#include "sokol_gfx.h"
void CameraDebug(ecs_iter_t *it);
ECS_COMPONENT_DECLARE(FlyCamera);

#define MAX_SPEED 10.0f
#define ACCELERATION 5.0f
#define DECELERATION 3.0f
#define MOUSE_SENSITIVITY 0.05f 

typedef struct {
    HMM_Vec3 position;
    HMM_Vec3 front;
    HMM_Vec3 up;
    HMM_Vec3 velocity;
    HMM_Vec2 rotation;  // x: yaw, y: pitch
    HMM_Vec2 lastMouse;
    bool rightMouseDown;
    float speedMultiplier;
    HMM_Vec3 moveDirection;
} FlyCamera;

static void ProcessKeyboardMovement(FlyCamera *camera, sapp_keycode key, bool pressed) {
    float input = pressed ? 1.0f : 0.0f;
    switch (key) {
        case SAPP_KEYCODE_W: camera->moveDirection.Z = input; break;
        case SAPP_KEYCODE_S: camera->moveDirection.Z = -input; break;
        case SAPP_KEYCODE_D: camera->moveDirection.X = input; break;
        case SAPP_KEYCODE_A: camera->moveDirection.X = -input; break;
        case SAPP_KEYCODE_E: camera->moveDirection.Y = input; break;
        case SAPP_KEYCODE_Q: camera->moveDirection.Y = -input; break;
        default: return;
    }
}

static void ProcessMouseMovement(FlyCamera *camera, HMM_Vec2 offset) {
    camera->rotation.X += offset.X * MOUSE_SENSITIVITY;
    camera->rotation.Y += offset.Y * MOUSE_SENSITIVITY;
    camera->rotation.Y = HMM_Clamp(-89.0f, camera->rotation.Y, 89.0f);
    HMM_Vec3 front = {
        HMM_CosF(HMM_ToRad(camera->rotation.X)) * HMM_CosF(HMM_ToRad(camera->rotation.Y)),
        HMM_SinF(HMM_ToRad(camera->rotation.Y)),
        HMM_SinF(HMM_ToRad(camera->rotation.X)) * HMM_CosF(HMM_ToRad(camera->rotation.Y))
    };
    camera->front = HMM_NormV3(front);
}

void CameraHandleEvent(ecs_world_t *world, const sapp_event* event) {
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wswitch"
    FlyCamera *camera = ecs_get_mut(world, ecs_id(FlyCamera), FlyCamera);
    if (!camera) return;

    switch (event->type) {
        case SAPP_EVENTTYPE_MOUSE_DOWN:
            if (event->mouse_button == SAPP_MOUSEBUTTON_RIGHT) {
                camera->rightMouseDown = true;
                camera->lastMouse = HMM_V2(event->mouse_x, event->mouse_y);
            }
            break;
        case SAPP_EVENTTYPE_MOUSE_UP:
            if (event->mouse_button == SAPP_MOUSEBUTTON_RIGHT) {
                camera->rightMouseDown = false;
            }
            break;
        case SAPP_EVENTTYPE_KEY_DOWN:
        case SAPP_EVENTTYPE_KEY_UP:
            ProcessKeyboardMovement(camera, event->key_code, event->type == SAPP_EVENTTYPE_KEY_DOWN);
            break;
        case SAPP_EVENTTYPE_MOUSE_MOVE:
            if (camera->rightMouseDown) {
                HMM_Vec2 currentMouse = HMM_V2(event->mouse_x, event->mouse_y);
                HMM_Vec2 offset = HMM_SubV2(currentMouse, camera->lastMouse);
                offset.Y = -offset.Y; // Reverse Y axis
                ProcessMouseMovement(camera, offset);
                camera->lastMouse = currentMouse;
            }
            break;
    }
    #pragma GCC diagnostic pop
}

static void ApplyCameraMovement(FlyCamera *camera, float dt) {
    HMM_Vec3 right = HMM_Cross(camera->front, camera->up);
    HMM_Vec3 worldUp = {0.0f, 1.0f, 0.0f};

    HMM_Vec3 desiredVelocity = HMM_MulV3F(HMM_AddV3(
        HMM_AddV3(
            HMM_MulV3F(camera->front, camera->moveDirection.Z),
            HMM_MulV3F(right, camera->moveDirection.X)
        ),
        HMM_MulV3F(worldUp, camera->moveDirection.Y)
    ), MAX_SPEED * camera->speedMultiplier);

    // Smooth acceleration
    HMM_Vec3 accelerationVector = HMM_SubV3(desiredVelocity, camera->velocity);
    float accelerationMagnitude = HMM_LenV3(accelerationVector);
    if (accelerationMagnitude > 0.01f) {
        accelerationVector = HMM_MulV3F(HMM_NormV3(accelerationVector), 
            HMM_MIN(accelerationMagnitude, ACCELERATION * dt));
        camera->velocity = HMM_AddV3(camera->velocity, accelerationVector);
    } else if (HMM_LenV3(camera->velocity) > 0.01f) {
        // Apply deceleration when no input
        camera->velocity = HMM_MulV3F(camera->velocity, HMM_MAX(0.0f, 1.0f - DECELERATION * dt));
    } else {
        camera->velocity = HMM_V3(0, 0, 0);
    }

    camera->position = HMM_AddV3(camera->position, HMM_MulV3F(camera->velocity, dt));
}

void CameraMovementSystem(ecs_iter_t *it) {
    FlyCamera *camera = ecs_get_mut(it->world, ecs_id(FlyCamera), FlyCamera);
    if (!camera) return;
    static bool wasRightMouseDown = false;
    if (camera->rightMouseDown) {
        sapp_set_mouse_cursor(SAPP_MOUSECURSOR_CROSSHAIR);
    } else {
        sapp_set_mouse_cursor(SAPP_MOUSECURSOR_DEFAULT);
    }
    ApplyCameraMovement(camera, it->delta_time);
    // CameraDebug(it);
}

static void CameraModuleImport(ecs_world_t *world) {
    ECS_MODULE(world, CameraModule);
    float aspect_ratio = (float)sapp_width() / (float)sapp_height();
    ECS_COMPONENT_DEFINE(world, FlyCamera);
    ECS_SYSTEM(world, CameraMovementSystem, EcsOnUpdate, FlyCamera);
}

HMM_Mat4 GetViewMatrix(ecs_world_t *world) {
    const FlyCamera *camera = ecs_singleton_get(world, FlyCamera);
    HMM_Mat4 view = HMM_LookAt_RH(camera->position, HMM_AddV3(camera->position, camera->front), camera->up);
    float aspect_ratio = (float)sapp_width() / (float)sapp_height();
    const HMM_Mat4 projection =  HMM_Perspective_RH_ZO(45.0f, aspect_ratio, 0.1f, 100.0f);
    return HMM_MulM4(projection, view);
}

void CameraDebug(ecs_iter_t *it) {
    const FlyCamera *camera = ecs_singleton_get(it->world, FlyCamera);
    FlyCamera *cameraMut = ecs_get_mut(it->world, ecs_id(FlyCamera), FlyCamera);
    if (!camera) return;
    if (igCollapsingHeader_TreeNodeFlags("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
      igIndent(10);
      igText("Position: %.2f, %.2f, %.2f", camera->position.X, camera->position.Y, camera->position.Z);
      igText("Rotation: %.2f, %.2f", camera->rotation.X, camera->rotation.Y);
      igSliderFloat("Speed", &cameraMut->speedMultiplier, 0.01f, 0.5f, "%.3f", ImGuiSliderFlags_None);
      igUnindent(10);
    }
}
