// clang-format off
#include "handmade_math.h"
#include "sokol_app.h"
#include "sokol_gfx.h"
#include "sokol_log.h"
#include "str_utils.h"
#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "includes/imgui_font.h"
#include "modules/renderer.h"
#include "modules/camera.h"
#define SOKOL_IMGUI_IMPL
#include "sokol_imgui.h"
#define SOKOL_GFX_IMGUI_IMPL
#include "sokol_gfx_imgui.h"
static struct CTX {
  ecs_world_t *world;
} ctx ;

void setup_imgui_font();

static sgimgui_t sgimgui;
static void init() {
      sg_setup(&(sg_desc){
          .environment = sglue_environment(),
          .logger.func = slog_func,
      });
      sdtx_setup(&(sdtx_desc_t){
          .fonts[0] = sdtx_font_oric(),
          .logger.func = slog_func,
      });
      simgui_setup(&(simgui_desc_t){
          .logger.func = slog_func,
          .sample_count = sapp_sample_count(),
      });
      const sgimgui_desc_t desc = {};
      setup_imgui_font();
      sgimgui_init(&sgimgui, &desc);
      float aspect_ratio = (float)sapp_width() / (float)sapp_height();
      ECS_IMPORT(ctx.world, CameraModule);
      ECS_IMPORT(ctx.world, RendererModule);
      ecs_singleton_set(ctx.world, FlyCamera, {
          // .position = {-3.33f, .6f, -5.70f},
          .position = {5.0f, 5.0f, 5.0f},
          .front = {0.66f, -0.12f, 0.74f},
          .up = {0.0f, 1.0f, 0.0f},
          .velocity = {0.0f, 0.0f, 0.0f},
          .rotation = {7.13f, 6.17f},
          .speedMultiplier = 0.05f,
          .moveDirection = {0}
      });
      ecs_entity_t cubeEntity = ecs_entity(ctx.world, {.name = "Cube"});
      AddCube(ctx.world, cubeEntity,(HMM_Vec3){0,3.5f,0},(HMM_Vec3){0},(HMM_Vec3){1,1,1},(HMM_Vec3){0.5f,1.0f,0.5f},true);
      ecs_entity_t pyramidEntity = ecs_entity(ctx.world, {.name = "Pyramid"});
      AddPyramid(ctx.world, pyramidEntity,(HMM_Vec3){3,3.5f,0},(HMM_Vec3){0},(HMM_Vec3){1,1,1},(HMM_Vec3){0.5f,1.0f,0.5f},true);
      ecs_entity_t floorEntity = ecs_entity(ctx.world, {.name = "Floor"});
      AddCube(ctx.world, floorEntity,(HMM_Vec3){1.0,0.5,0},(HMM_Vec3){0},(HMM_Vec3){35,1,35},(HMM_Vec3){1.0f,0.5f,0},false);

}

static void input(const sapp_event *ev) {
      simgui_handle_event(ev);
      CameraHandleEvent(ctx.world, ev);
}
static void cleanup() {
      sgimgui_discard(&sgimgui);
      simgui_shutdown();
      sdtx_shutdown();
      sg_shutdown();
      ecs_fini(ctx.world);
}
void frame() {
      const float deltaTime = sapp_frame_duration();
      const int width = sapp_width();
      const int height = sapp_height();
      simgui_new_frame(&(simgui_frame_desc_t){
          .width = width,
          .height = height,
          .delta_time = deltaTime,
          .dpi_scale = sapp_dpi_scale()
      });

      float debugWindowHeight = height * 0.8f;
      float debugWindowWidth = 340.0f;  // You can adjust this value as needed
      ImGuiWindowFlags window_flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse;
      igSetNextWindowPos((ImVec2){10, (width - debugWindowHeight) / 2}, ImGuiCond_Always, (ImVec2){0, 0});
      igSetNextWindowSize((ImVec2){debugWindowWidth, debugWindowHeight}, ImGuiCond_Always);
      igBegin("Systems",NULL,window_flags);
      igEnd();
      ecs_progress(ctx.world, deltaTime);
}

sapp_desc sokol_main(int argc, char *argv[]) {
    ctx.world = ecs_init();
      return (sapp_desc){
          .init_cb = init,
          .frame_cb = frame,
          .cleanup_cb = cleanup,
          .event_cb = input,
          .width = 2080,
          .height = 920,
          .sample_count = 4,
          .window_title = "app",
          .icon.sokol_default = true,
          .logger.func = slog_func};
}
void setup_imgui_font(void) {
      ImGuiIO *io = igGetIO();
      ImFontConfig font_cfg;
      font_cfg.FontDataOwnedByAtlas = false;
      font_cfg.OversampleH = 2;
      font_cfg.OversampleV = 2;
      font_cfg.RasterizerMultiply = 1.5f;
      ImFont *font = ImFontAtlas_AddFontFromMemoryTTF(
          io->Fonts, dump_font, sizeof(dump_font), 16.0f, &font_cfg, NULL);

      if (font == NULL) {
        // Handle font loading failure
        fprintf(stderr, "Failed to load font\n");
        return;
      }
      // Create font texture and linear-filtering sampler for the custom font
      simgui_font_tex_desc_t font_texture_desc = {0};
      font_texture_desc.min_filter = SG_FILTER_LINEAR;
      font_texture_desc.mag_filter = SG_FILTER_LINEAR;
      simgui_create_fonts_texture(&font_texture_desc);

}

