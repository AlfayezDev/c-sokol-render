#pragma once
// clang-format off
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "flecs.h"
#include "handmade_math.h"
#include "shapes.h"
#include "sokol_app.h"
#include "sokol_gfx.h"
#include "sokol_glue.h"
#include "sokol_debugtext.h"
#include "sokol_log.h"
#include "cube.glsl.h"
#include "sokol_imgui.h"
#include "../includes/str_utils.h"
#include "camera.h"
ECS_COMPONENT_DECLARE(ObjectTransform);
ECS_COMPONENT_DECLARE(ObjectMaterial);
ECS_COMPONENT_DECLARE(ObjectShape);
static int sizeofIndices = sizeof(CubeIndices)/sizeof(CubeIndices[0]);

typedef struct {
    sg_buffer vertexBuffer;
    sg_buffer indexBuffer;
    int indexCount;
} ObjectShape;

typedef struct {
    const char* label;
    HMM_Vec3 color;
    bool castsShadow;
    ecs_entity_t shape;
} ObjectMaterial;

typedef struct {
    const char* label;
    HMM_Vec3 position;
    HMM_Vec3 rotation;
    HMM_Vec3 scale;
    HMM_Mat4 model;
} ObjectTransform;

static struct {
    float lightSource;
    sg_image shadow_map;
    sg_sampler shadow_sampler;
    struct {
        sg_pass_action passAction;
        sg_attachments attachments;
        sg_pipeline pipeline;
    } shadow;
    struct {
        sg_pass_action passAction;
        sg_pipeline pipeline;
    } display;
    struct {
        sg_pass_action passAction;
        sg_pipeline pipeline;
        ObjectShape bindings;
        float totalElapsedTime;
    } skybox;
    ecs_entity_t cubeShape;
    ecs_entity_t pyramidShape;
} RENDERER_STATE;
void debugRenderObject(ObjectTransform *obj, int index);

void InitRenderState(ecs_world_t *world) {
    RENDERER_STATE.skybox.totalElapsedTime = 0.0f;
    // Initialize shadow map and samplers
    RENDERER_STATE.shadow_map = sg_make_image(&(sg_image_desc){
        .render_target = true,
        .width = 2048,
        .height = 2048,
        .pixel_format = SG_PIXELFORMAT_DEPTH,
        .sample_count = 1,
        .label = "shadow-map",
    });

    RENDERER_STATE.shadow_sampler = sg_make_sampler(&(sg_sampler_desc){
        .min_filter = SG_FILTER_LINEAR,
        .mag_filter = SG_FILTER_LINEAR,
        .wrap_u = SG_WRAP_CLAMP_TO_EDGE,
        .wrap_v = SG_WRAP_CLAMP_TO_EDGE,
        .compare = SG_COMPAREFUNC_LESS,
        .label = "shadow-sampler",
    });

    RENDERER_STATE.shadow.attachments = sg_make_attachments(&(sg_attachments_desc){
        .depth_stencil.image = RENDERER_STATE.shadow_map,
        .label = "shadow-pass",
    });

    RENDERER_STATE.shadow.pipeline = sg_make_pipeline(&(sg_pipeline_desc){
        .layout = {
            .buffers[0].stride = 6 * sizeof(float),
            .attrs = {
                [ATTR_ShadowVertexShader_position].format = SG_VERTEXFORMAT_FLOAT3,
            },
        },
        .shader = sg_make_shader(shadow_shader_desc(sg_query_backend())),
        .index_type = SG_INDEXTYPE_UINT16,
        .cull_mode = SG_CULLMODE_FRONT,
        .sample_count = 1,
        .depth = {
            .pixel_format = SG_PIXELFORMAT_DEPTH,
            .compare = SG_COMPAREFUNC_LESS_EQUAL,
            .write_enabled = true,
        },
        .colors[0].pixel_format = SG_PIXELFORMAT_NONE,
        .label = "shadow-pipeline"
    });

    RENDERER_STATE.display.pipeline = sg_make_pipeline(&(sg_pipeline_desc){
        .layout = {
            .attrs = {
                [ATTR_DisplayVertexShader_position].format = SG_VERTEXFORMAT_FLOAT3,
                [ATTR_DisplayVertexShader_normal].format = SG_VERTEXFORMAT_FLOAT3,
            }
        },
        .shader = sg_make_shader(display_shader_desc(sg_query_backend())),
        .index_type = SG_INDEXTYPE_UINT16,
        .cull_mode = SG_CULLMODE_BACK,
        .depth = {
            .compare = SG_COMPAREFUNC_LESS_EQUAL,
            .write_enabled = true,
        },
        .label = "display-pipeline",
    });

    // Create shape buffers
    RENDERER_STATE.cubeShape = ecs_new_id(world);
    ObjectShape cubeBuffer = {
        .vertexBuffer = sg_make_buffer(&(sg_buffer_desc){
            .data = SG_RANGE(CubeVertices),
            .label = "cube-vertices"
        }),
        .indexBuffer = sg_make_buffer(&(sg_buffer_desc){
            .type = SG_BUFFERTYPE_INDEXBUFFER,
            .data = SG_RANGE(CubeIndices),
            .label = "cube-indices"
        }),
        .indexCount = sizeof(CubeIndices) / sizeof(CubeIndices[0])
    };
    ecs_set_id(world, RENDERER_STATE.cubeShape, ecs_id(ObjectShape), sizeof(ObjectShape), &cubeBuffer);

    RENDERER_STATE.pyramidShape = ecs_new_id(world);
    ObjectShape pyramidBuffer = {
        .vertexBuffer = sg_make_buffer(&(sg_buffer_desc){
            .data = SG_RANGE(PyramidVertices),
            .label = "pyramid-vertices"
        }),
        .indexBuffer = sg_make_buffer(&(sg_buffer_desc){
            .type = SG_BUFFERTYPE_INDEXBUFFER,
            .data = SG_RANGE(PyramidIndices),
            .label = "pyramid-indices"
        }),
        .indexCount = sizeof(PyramidIndices) / sizeof(PyramidIndices[0])
    };
    ecs_set_id(world, RENDERER_STATE.pyramidShape, ecs_id(ObjectShape), sizeof(ObjectShape), &pyramidBuffer);

    RENDERER_STATE.skybox.bindings = (ObjectShape) {
        .vertexBuffer = sg_make_buffer(&(sg_buffer_desc){
            .data = SG_RANGE(SkyboxVertices),
            .label = "Skybox-vertices"
        }),
        .indexBuffer = sg_make_buffer(&(sg_buffer_desc){
            .type = SG_BUFFERTYPE_INDEXBUFFER,
            .data = SG_RANGE(SkyboxIndices),
            .label = "Skybox-indices"
        }),
        .indexCount = sizeof(SkyboxIndices) / sizeof(SkyboxIndices[0])
    };
    RENDERER_STATE.skybox.pipeline = sg_make_pipeline(&(sg_pipeline_desc){
            .layout = {
                .buffers[0].stride = 3 * sizeof(float),
                .attrs = {
                    [ATTR_SkyboxVertexShader_position].format = SG_VERTEXFORMAT_FLOAT3,
                },
            },
            .shader = sg_make_shader(skybox_shader_desc(sg_query_backend())),
        .index_type = SG_INDEXTYPE_UINT16,
            .depth = {
                .compare = SG_COMPAREFUNC_LESS_EQUAL,
            },
            .cull_mode = SG_CULLMODE_NONE,
            .label = "skybox-pipeline",
        });
}

void AddShape(ecs_world_t *world, ecs_entity_t it, ecs_entity_t shapeEntity, HMM_Vec3 position, HMM_Vec3 rotation, HMM_Vec3 scale, HMM_Vec3 color, bool casts_shadow) {
    const char* entity_name = ecs_get_name(world, it);
    ObjectTransform transform = {
        .label = entity_name, 
        .position = position,
        .rotation = rotation,
        .scale = scale,
    };
    ObjectMaterial material = {
        .label = entity_name, 
        .color = color,
        .castsShadow = casts_shadow,
        .shape = shapeEntity
    };
    ecs_set_id(world, it, ecs_id(ObjectTransform), sizeof(ObjectTransform), &transform);
    ecs_set_id(world, it, ecs_id(ObjectMaterial), sizeof(ObjectMaterial), &material);
}

void RenderSkybox(ecs_iter_t *it,HMM_Vec3 lightDirection) {
    RENDERER_STATE.skybox.totalElapsedTime += it->delta_time;
    const HMM_Mat4 viewProjection = GetViewMatrix(it->world);
    sg_apply_pipeline(RENDERER_STATE.skybox.pipeline);
    sg_apply_bindings(&(sg_bindings){
          .vertex_buffers[0] = RENDERER_STATE.skybox.bindings.vertexBuffer,
          .index_buffer = RENDERER_STATE.skybox.bindings.indexBuffer
      });

    HMM_Mat4 inverseProjection = HMM_InvGeneralM4(viewProjection);
    SkyboxVertexShaderParams_t vertexParams = {
        .inverseProjection = inverseProjection,
    };
    sg_apply_uniforms(SG_SHADERSTAGE_VS, SLOT_SkyboxVertexShaderParams, &SG_RANGE(vertexParams));
    SkyboxFragmentShaderParams_t skyboxFSParams = {
        .elapsedTime = RENDERER_STATE.skybox.totalElapsedTime,  // Use accumulated time here
        .sunDirection = HMM_V3(0.5f, 0.5f, -0.5f),  // Example sun direction
        .skyColorTop = HMM_V3(0.4f, 0.7f, 1.0f),
        .skyColorBottom = HMM_V3(0.8f, 0.9f, 1.0f),
        .sunColor = HMM_V3(1.0f, 0.9f, 0.7f),
        .cloudColor = HMM_V3(1.0f, 1.0f, 1.0f),
        .cloudScale = 1.0f,
        .cloudSpeed = 0.001f
    };
    sg_apply_uniforms(SG_SHADERSTAGE_FS, SLOT_SkyboxFragmentShaderParams, &SG_RANGE(skyboxFSParams));
    sg_draw(0, RENDERER_STATE.skybox.bindings.indexCount, 1);
}
void RenderScene(ecs_iter_t *it, HMM_Vec3 lightPosition) {
    ObjectTransform *objectTransforms = ecs_field(it, ObjectTransform, 1);
    ObjectMaterial *objectsMaterials = ecs_field(it, ObjectMaterial, 2);
    // Camera
    const FlyCamera *camera = ecs_singleton_get(it->world, FlyCamera);
    const HMM_Mat4 viewProjection = GetViewMatrix(it->world);
    // Light setup
    const HMM_Mat4 lightView = HMM_LookAt_RH(lightPosition, HMM_V3(0.0f, 0.0f, 0.0f), HMM_V3(0.0f, 1.0f, 0.0f));
    const HMM_Mat4 lightProjection = HMM_Orthographic_RH_ZO(-10.0f, 10.0f, -10.0f, 10.0f, 0.1f, 50.0f);
    const HMM_Mat4 lightViewProjection = HMM_MulM4(lightProjection, lightView);

    // Render skybox
    RenderSkybox(it, lightPosition);

    // Render objects
    sg_apply_pipeline(RENDERER_STATE.display.pipeline);
    DisplayFragmentShaderParams_t sceneParams = {
        .lightDirection = HMM_NormV3(lightPosition),
        .cameraPosition = camera->position,
    };
    sg_apply_uniforms(SG_SHADERSTAGE_FS, SLOT_DisplayFragmentShaderParams, &SG_RANGE(sceneParams));

    for (int i = 0; i < it->count; i++) {
        const ObjectShape *shapeBuffer = ecs_get(it->world, objectsMaterials[i].shape, ObjectShape);
        sg_bindings bindings = {
            .vertex_buffers[0] = shapeBuffer->vertexBuffer,
            .index_buffer = shapeBuffer->indexBuffer,
            .fs = {
                .images[SLOT_shadowMap] = RENDERER_STATE.shadow_map,
                .samplers[SLOT_shadowSampler] = RENDERER_STATE.shadow_sampler,
            }
        };
        sg_apply_bindings(&bindings);
        DisplayVertexShaderParams_t modelParams = {
            .modelViewProjection = HMM_MulM4(viewProjection, objectTransforms[i].model),
            .model = objectTransforms[i].model,
            .lightModelViewProjection = HMM_MulM4(lightViewProjection, objectTransforms[i].model),
            .diffuseColor = objectsMaterials[i].color,
        };
        sg_apply_uniforms(SG_SHADERSTAGE_VS, SLOT_DisplayVertexShaderParams, &SG_RANGE(modelParams));
        sg_draw(0, shapeBuffer->indexCount, 1);
    }
}
void RenderSystem(ecs_iter_t *it) {
    ObjectTransform *objectTransforms = ecs_field(it, ObjectTransform, 1);
    ObjectMaterial *objectsMaterials = ecs_field(it, ObjectMaterial, 2);
    // Light controls
    const float t = it->delta_time;
    RENDERER_STATE.lightSource += 0.01f * t;
    const HMM_Mat4 rym = HMM_Rotate_RH(RENDERER_STATE.lightSource, HMM_V3(0.0f, 1.0f, 0.0f));
    const HMM_Vec4 lightPosition = HMM_MulM4V4(rym, HMM_V4(10.0f, 10.0f, -10.0f, 1.0f));

    // Camera
    const FlyCamera *camera = ecs_singleton_get(it->world, FlyCamera);
    const HMM_Mat4 viewProjection = GetViewMatrix(it->world);

    // Light setup
    const HMM_Mat4 lightView = HMM_LookAt_RH(lightPosition.XYZ, HMM_V3(0.0f, 0.0f, 0.0f), HMM_V3(0.0f, 1.0f, 0.0f));
    const HMM_Mat4 lightProjection = HMM_Orthographic_RH_ZO(-10.0f, 10.0f, -10.0f, 10.0f, 0.1f, 50.0f);
    const HMM_Mat4 lightViewProjection = HMM_MulM4(lightProjection, lightView);

    {//== Shadow pass ===//
    sg_begin_pass(&(sg_pass){ 
            .action.depth.load_action = SG_LOADACTION_CLEAR,
            .action.depth.store_action = SG_STOREACTION_STORE,
            .action.depth.clear_value = 1.0f,
            .attachments = RENDERER_STATE.shadow.attachments 
    });
            sg_apply_pipeline(RENDERER_STATE.shadow.pipeline);
            for (int i = 0; i < it->count; i++) {
                ObjectMaterial *material = &objectsMaterials[i];
                if (!material->castsShadow) continue;
                const ObjectShape *shapeBuffer = ecs_get(it->world, material->shape, ObjectShape);
                sg_bindings bindings = {
                    .vertex_buffers[0] = shapeBuffer->vertexBuffer,
                    .index_buffer = shapeBuffer->indexBuffer
                };
                sg_apply_bindings(&bindings);

                ShadowVertexShaderParams_t shadowParams = {
                    .modelViewProjection = HMM_MulM4(lightViewProjection, objectTransforms[i].model)
                };
                sg_apply_uniforms(SG_SHADERSTAGE_VS, SLOT_ShadowVertexShaderParams, &SG_RANGE(shadowParams));
                sg_draw(0, shapeBuffer->indexCount, 1);
            }
    sg_end_pass();
    }

    sg_begin_pass(&(sg_pass){
            .action.colors[0].load_action = SG_LOADACTION_CLEAR,
            .action.colors[0].clear_value = { 0.25f, 0.25f, 0.5f, 1.0f},
            .swapchain = sglue_swapchain()
    });
        RenderScene(it, lightPosition.XYZ);  // Assume this function encapsulates your 3D rendering
        simgui_render();
    sg_end_pass();

    sg_commit();
}
HMM_Mat4 CalculateModelMatrix(ObjectTransform *obj);
void TransformSystem(ecs_iter_t *it) {
    ObjectTransform *renderableObjects = ecs_field(it, ObjectTransform, 1);
    igCollapsingHeader_TreeNodeFlags("Transforms", ImGuiTreeNodeFlags_DefaultOpen);
    igIndent(10);

    for (int i = 0; i < it->count; i++) { 
        ObjectTransform *obj = &renderableObjects[i];
        obj->model = CalculateModelMatrix(obj);
        debugRenderObject(obj,i);
    }

}

void RendererModuleImport(ecs_world_t *world) {
    ECS_MODULE(world, RendererModule);
    ECS_COMPONENT_DEFINE(world, ObjectTransform);
    ECS_COMPONENT_DEFINE(world, ObjectMaterial);
    ECS_COMPONENT_DEFINE(world, ObjectShape);
    InitRenderState(world);
    ECS_SYSTEM(world,TransformSystem, EcsOnUpdate, ObjectTransform,ObjectMaterial);
    ECS_SYSTEM(world, RenderSystem, EcsOnUpdate, ObjectTransform);
}

HMM_Mat4 CalculateModelMatrix(ObjectTransform *obj) {
    return HMM_MulM4(
                // transforms by scale
                HMM_MulM4(
                    HMM_MulM4(
                        // position by rotation X
                        HMM_Translate(obj->position), HMM_Rotate_RH(obj->rotation.X, HMM_V3(1.0f, 0.0f, 0.0f))
                    ), 
                    HMM_MulM4(
                        // rotation y by rotation z
                        HMM_Rotate_RH( obj->rotation.Y, HMM_V3(0.0f, 1.0f, 0.0f)), HMM_Rotate_RH( obj->rotation.Z, HMM_V3(0.0f, 0.0f, 1.0f))
                    )
                ),
                HMM_Scale(obj->scale)
    );
}

void AddCube(ecs_world_t *world, ecs_entity_t it, HMM_Vec3 position, HMM_Vec3 rotation, HMM_Vec3 scale, HMM_Vec3 color, bool castsShadow) {
    AddShape(world, it, RENDERER_STATE.cubeShape, position, rotation, scale, color, castsShadow);
}

void AddPyramid(ecs_world_t *world, ecs_entity_t it, HMM_Vec3 position, HMM_Vec3 rotation, HMM_Vec3 scale, HMM_Vec3 color, bool castsShadow) {
    AddShape(world, it, RENDERER_STATE.pyramidShape, position, rotation, scale, color, castsShadow);
}
bool igDragHMM_Vec3(const char* label, HMM_Vec3* v, float v_speed, float v_min, float v_max, const char* format, ImGuiSliderFlags flags) {
    float temp[3] = {v->X, v->Y, v->Z};
    bool changed = igDragFloat3(label, temp, v_speed, v_min, v_max, format, flags);
    if (changed) {
        v->X = temp[0];
        v->Y = temp[1];
        v->Z = temp[2];
    }
    return changed;
}
void debugRenderObject(ObjectTransform *obj, int index) {
    char label[64];
    snprintf(label, sizeof(label), "%s##%d", obj->label, index);
    
    if (igTreeNode_Str(label)) {
        // Position
        igText("Position");
        igSameLine(0, -1);
        igPushID_Str("Position");
        igDragHMM_Vec3("", &obj->position, 0.1f, -FLT_MAX, FLT_MAX, "%.2f", ImGuiSliderFlags_None);
        igPopID();

        // Rotation
        igText("Rotation");
        igSameLine(0, -1);
        igPushID_Str("Rotation");
        igDragHMM_Vec3("", &obj->rotation, 0.1f, -360.0f, 360.0f, "%.2f", ImGuiSliderFlags_None);
        igPopID();

        // Scale
        igText("Scale");
        igSameLine(0, -1);
        igPushID_Str("Scale");
        igDragHMM_Vec3("", &obj->scale, 0.1f, 0.0f, FLT_MAX, "%.2f", ImGuiSliderFlags_None);
        igPopID();


        igTreePop();
    }
    igEnd();
}
