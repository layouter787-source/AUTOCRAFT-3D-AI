// SPDX-License-Identifier: GPL-2.0-or-later
// AUTOCRAFT Android native shell. All application logic and UI rendering are C++.
#include <android/asset_manager.h>
#include <android/configuration.h>
#include <android/asset_manager_jni.h>
#include <android/log.h>
#include <android/input.h>
#include <android/native_window.h>
#include <android_native_app_glue.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstddef>
#include <cstring>
#include <fstream>
#include <limits>
#include <string>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>

#include "autocraft/engine.hpp"
#include "autocraft/viewport_camera.hpp"
#include "autocraft/limits.hpp"
#include "autocraft/project_io.hpp"
#define NANOSVG_IMPLEMENTATION
#include "third_party/nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "third_party/nanosvgrast.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "third_party/stb_truetype.h"

#define LOG_TAG "AutoCraftNative"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace autocraft_mobile {

struct Color {
  GLubyte r, g, b, a;
};
static Color rgb(unsigned int value, GLubyte alpha = 255)
{
  return {static_cast<GLubyte>((value >> 16) & 0xff),
          static_cast<GLubyte>((value >> 8) & 0xff),
          static_cast<GLubyte>(value & 0xff),
          alpha};
}

struct Vertex {
  float x, y, z, u, v;
  Color color;
};

class NativeUiRenderer {
 public:
  bool initialize(AAssetManager *assets)
  {
    if (!createProgram()) {
      return false;
    }
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, x)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, u)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, color)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, z)));
    glBindVertexArray(0);

    loadFont();
    loadIcons(assets);
    solidBatch_.reserve(6000);
    meshBatch_.reserve(12000);
    wireBatch_.reserve(12000);
    iconBatch_.reserve(240);
    textBatch_.reserve(2400);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);
    ready_ = true;
    return true;
  }

  void shutdown()
  {
    if (iconAtlas_) glDeleteTextures(1, &iconAtlas_);
    iconAtlas_ = 0;
    iconUvs_.clear();
    solidBatch_.clear();
    meshBatch_.clear();
    wireBatch_.clear();
    iconBatch_.clear();
    textBatch_.clear();
    if (fontTexture_) glDeleteTextures(1, &fontTexture_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (program_) glDeleteProgram(program_);
    fontTexture_ = vbo_ = vao_ = program_ = 0;
    ready_ = false;
  }

  bool ready() const { return ready_; }

  void render(float widthPx, float heightPx, float density,
              const std::vector<autocraft::Object> &objects,
              autocraft::ObjectId selectedObject,
              int activeTool, bool playing, const autocraft::OrbitCamera &camera,
              bool primitiveMenuOpen,
              const std::string &message)
  {
    if (!ready_) return;
    density_ = std::max(0.75f, density);
    width_ = widthPx / density_;
    height_ = heightPx / density_;
    solidBatch_.clear();
    meshBatch_.clear();
    wireBatch_.clear();
    iconBatch_.clear();
    textBatch_.clear();
    glViewport(0, 0, static_cast<GLsizei>(widthPx), static_cast<GLsizei>(heightPx));
    glClearColor(0.055f, 0.067f, 0.086f, 1.0f);
    glClearDepthf(1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const float header = 54.0f;
    const float timeline = std::min(104.0f, height_ * 0.22f);
    const float tools = 58.0f;
    const bool tablet = width_ >= 720.0f;
    const float inspector = tablet ? 206.0f : 0.0f;
    const float vx = tools;
    const float vy = header;
    const float vw = std::max(80.0f, width_ - tools - inspector);
    const float vh = std::max(80.0f, height_ - header - timeline);

    // App frame.
    rect(0, 0, width_, header, rgb(0x111720));
    rect(0, header, tools, height_ - header - timeline, rgb(0x151C26));
    rect(vx, vy, vw, vh, rgb(0x1B222D));
    rect(0, height_ - timeline, width_, timeline, rgb(0x121821));

    icon("box", 15, 14, 25, rgb(0x72B6FF));
    text("AUTOCRAFT 3D", 48, 33, 16, rgb(0xF1F5F9));
    text("NATIVE WORKSPACE", 48, 46, 8, rgb(0x8290A2));

    // Top actions: open, save, undo, redo and create.
    const float actionY = 10;
    const float actionSize = 34;
    const float actionGap = 7;
    const std::array<const char *, 5> actions = {
        "folder-open", "save", "undo-2", "redo-2", "plus"};
    for (int i = 0; i < 5; ++i) {
      const float x = width_ - 10.0f - (5 - i) * (actionSize + actionGap);
      rect(x, actionY, actionSize, actionSize, i == 4 ? rgb(0x24558A) : rgb(0x202B39));
      icon(actions[i], x + 7, actionY + 7, 20, rgb(0xE5EDF6));
    }
    text("OBJECTS " + std::to_string(objects.size()), width_ - 224, 48, 8, rgb(0x9BAABD));

    // Tool shelf. The same tool identifiers drive the native command layer later.
    const std::array<const char *, 8> toolIcons = {
        "move-3d", "rotate-3d", "scaling", "hand",
        "pencil", "brush", "eraser", "layers-2"};
    const std::array<const char *, 8> toolNames = {
        "MOVE", "ROTATE", "SCALE", "NAVIGATE",
        "DRAW", "SCULPT", "ERASE", "LAYERS"};
    for (int i = 0; i < 8; ++i) {
      const float y = header + 10 + i * 47;
      if (activeTool == i) {
        rect(7, y, 44, 42, rgb(0x254B71));
        rect(5, y + 8, 2.5f, 26, rgb(0x77B8FF));
      }
      icon(toolIcons[i], 17, y + 9, 24,
           activeTool == i ? rgb(0xC4E2FF) : rgb(0xA2AFBF));
    }

    // The ground grid is projected from world space by drawScene, not drawn
    // as screen-aligned 2D decoration.
    drawScene(vx + vw * 0.5f, vy + vh * 0.48f,
              std::min(vw, vh), camera, objects, selectedObject);
    text("USER PERSPECTIVE", vx + 12, vy + 20, 9, rgb(0xA0AEC0));
    if (!objects.empty()) {
      std::size_t vertices = 0;
      std::size_t triangles = 0;
      for (const auto &object : objects) {
        vertices += object.mesh.positions_m.size();
        triangles += object.mesh.triangles.size() / 3;
      }
      text("MESH  " + std::to_string(vertices) + " VTX  " +
               std::to_string(triangles) + " FACES",
           vx + vw - 190, vy + 20, 8, rgb(0x9CB4CD));
    }
    text("GRID  |  SOLID  |  ARM64", vx + 12, vy + vh - 14, 8, rgb(0x8795A8));
    text(message.empty() ? "TOUCH A TOOL  •  + TO ADD A CUBE" : message,
         vx + 12, vy + 38, 8, rgb(0x73B9FF));

    if (tablet) {
      const float ix = width_ - inspector;
      rect(ix, header, inspector, height_ - header - timeline, rgb(0x171F29));
      line(ix, header, ix, height_ - timeline, 1, rgb(0x2B3745));
      text("SCENE", ix + 15, header + 24, 11, rgb(0xE8EEF5));
      icon("layers-2", ix + inspector - 34, header + 10, 18, rgb(0xA9B8C9));
      text("COLLECTION", ix + 15, header + 56, 8, rgb(0x8190A3));
      icon("eye", ix + 15, header + 68, 16, rgb(0xAAB8C8));
      const auto selectedIt = std::find_if(objects.begin(), objects.end(),
          [&](const autocraft::Object &item) { return item.id == selectedObject; });
      if (selectedIt == objects.end()) {
        text("No object selected", ix + 40, header + 81, 9, rgb(0xAAB8C8));
        text("Tap a mesh in the viewport", ix + 15, header + 112, 8, rgb(0x8492A4));
      }
      else {
        const autocraft::Transform &t = selectedIt->transform;
        text(selectedIt->name, ix + 40, header + 81, 10, rgb(0xDDE6F0));
        text("TRANSFORM", ix + 15, header + 126, 9, rgb(0x7FAFE0));
        char values[96]{};
        text("LOCATION", ix + 15, header + 154, 8, rgb(0x8492A4));
        std::snprintf(values, sizeof(values), "X %.2f  Y %.2f  Z %.2f",
                      t.translation_m.x, t.translation_m.y, t.translation_m.z);
        text(values, ix + 15, header + 172, 8, rgb(0xD4DDE8));
        text("ROTATION", ix + 15, header + 204, 8, rgb(0x8492A4));
        std::snprintf(values, sizeof(values), "X %.2f  Y %.2f  Z %.2f",
                      t.rotation_euler_rad.x, t.rotation_euler_rad.y, t.rotation_euler_rad.z);
        text(values, ix + 15, header + 222, 8, rgb(0xD4DDE8));
        text("SCALE", ix + 15, header + 254, 8, rgb(0x8492A4));
        std::snprintf(values, sizeof(values), "X %.2f  Y %.2f  Z %.2f",
                      t.scale.x, t.scale.y, t.scale.z);
        text(values, ix + 15, header + 272, 8, rgb(0xD4DDE8));
      }
    }

    // Timeline: compact on phones, more room on tablets.
    const float ty = height_ - timeline;
    icon(playing ? "pause" : "play", 14, ty + 13, 22, rgb(0xEAF2FA));
    text("TIMELINE", 48, ty + 28, 10, rgb(0xDCE5EF));
    text("FRAME  001", 48, ty + 45, 8, rgb(0x8291A4));
    const float rulerX = 148.0f;
    const float rulerW = std::max(100.0f, width_ - rulerX - 18.0f);
    line(rulerX, ty + 36, rulerX + rulerW, ty + 36, 1, rgb(0x526174));
    for (int i = 0; i <= 20; ++i) {
      const float x = rulerX + rulerW * static_cast<float>(i) / 20.0f;
      line(x, ty + 29, x, ty + (i % 5 == 0 ? 48 : 42),
           1, rgb(i % 5 == 0 ? 0x9BAABD : 0x5B6A7B));
    }
    line(rulerX + rulerW * 0.12f, ty + 20,
         rulerX + rulerW * 0.12f, ty + 60, 2, rgb(0x75B7FF));
    text("KEYFRAMES   •   CHANNELS   •   PLAYBACK", rulerX, ty + 68, 8, rgb(0x78889B));
    flushBatches(vx, vy, vw, vh);
    if (primitiveMenuOpen) {
      // The compact primitive picker is flushed after the scene so it stays on top.
      solidBatch_.clear();
      iconBatch_.clear();
      textBatch_.clear();
      constexpr float tileWidth = 50.0f;
      constexpr float tileGap = 3.0f;
      const float menuX = std::max(62.0f, width_ - 286.0f);
      const float menuY = 56.0f;
      rect(menuX, menuY, 278.0f, 48.0f, rgb(0x101923, 248));
      const char *labels[] = {"CUBE", "PLANE", "SPHERE", "CYL", "CONE"};
      for (int i = 0; i < 5; ++i) {
        const float itemX = menuX + 8.0f + i * (tileWidth + tileGap);
        rect(itemX, menuY + 5.0f, tileWidth, 38.0f, rgb(i == 0 ? 0x294A69 : 0x202B38));
        text(labels[i], itemX + 4.0f, menuY + 29.0f, 7.5f, rgb(0xE5EDF6));
      }
      flush(solidBatch_, 0, 0);
      flush(iconBatch_, iconAtlas_, 1);
      flush(textBatch_, fontTexture_, 2);
    }
  }

  bool containsIcon(const std::string &name) const
  {
    return iconUvs_.find(name) != iconUvs_.end();
  }

 private:
  bool ready_ = false;
  struct IconUv { float u0, v0, u1, v1; };
  GLuint program_ = 0, vao_ = 0, vbo_ = 0, fontTexture_ = 0, iconAtlas_ = 0;
  GLint viewportLoc_ = -1, modeLoc_ = -1, textureLoc_ = -1;
  float width_ = 0, height_ = 0, density_ = 1;
  std::unordered_map<std::string, IconUv> iconUvs_;
  std::vector<Vertex> solidBatch_, meshBatch_, wireBatch_, iconBatch_, textBatch_;
  stbtt_bakedchar glyphs_[96]{};
  static constexpr int kFontAtlas = 512;

  GLuint compile(GLenum type, const char *source)
  {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
      char log[1024]{};
      glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
      LOGE("Shader compile failed: %s", log);
      glDeleteShader(shader);
      return 0;
    }
    return shader;
  }

  bool createProgram()
  {
    const char *vs = R"(#version 300 es
      precision highp float;
      layout(location=0) in vec2 aPosition;
      layout(location=1) in vec2 aUV;
      layout(location=2) in vec4 aColor;
      layout(location=3) in float aDepth;
      uniform vec2 uViewport;
      out vec2 vUV;
      out vec4 vColor;
      void main() {
        vec2 p = vec2((aPosition.x / uViewport.x) * 2.0 - 1.0,
                      1.0 - (aPosition.y / uViewport.y) * 2.0);
        gl_Position = vec4(p, aDepth, 1.0);
        vUV = aUV;
        vColor = aColor;
      })";
    const char *fs = R"(#version 300 es
      precision mediump float;
      in vec2 vUV;
      in vec4 vColor;
      uniform sampler2D uTexture;
      uniform int uMode;
      out vec4 fragColor;
      void main() {
        if (uMode == 0) fragColor = vColor;
        else if (uMode == 1) fragColor = texture(uTexture, vUV) * vColor;
        else fragColor = vec4(vColor.rgb, vColor.a * texture(uTexture, vUV).r);
      })";
    GLuint vertex = compile(GL_VERTEX_SHADER, vs);
    GLuint fragment = compile(GL_FRAGMENT_SHADER, fs);
    if (!vertex || !fragment) return false;
    program_ = glCreateProgram();
    glAttachShader(program_, vertex);
    glAttachShader(program_, fragment);
    glLinkProgram(program_);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    GLint linked = 0;
    glGetProgramiv(program_, GL_LINK_STATUS, &linked);
    if (!linked) {
      char log[1024]{};
      glGetProgramInfoLog(program_, sizeof(log), nullptr, log);
      LOGE("Program link failed: %s", log);
      return false;
    }
    viewportLoc_ = glGetUniformLocation(program_, "uViewport");
    modeLoc_ = glGetUniformLocation(program_, "uMode");
    textureLoc_ = glGetUniformLocation(program_, "uTexture");
    return true;
  }

  void pushQuad(std::vector<Vertex> &batch, float x0, float y0, float x1, float y1,
                float u0, float v0, float u1, float v1, Color color)
  {
    const Vertex a{x0, y0, 0.0f, u0, v0, color};
    const Vertex b{x1, y0, 0.0f, u1, v0, color};
    const Vertex c{x1, y1, 0.0f, u1, v1, color};
    const Vertex d{x0, y1, 0.0f, u0, v1, color};
    batch.insert(batch.end(), {a, b, c, a, c, d});
  }

  void flush(const std::vector<Vertex> &vertices, GLuint texture, int mode)
  {
    if (vertices.empty()) return;
    glUseProgram(program_);
    glUniform2f(viewportLoc_, width_, height_);
    glUniform1i(modeLoc_, mode);
    glUniform1i(textureLoc_, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                 vertices.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));
    glBindVertexArray(0);
  }

  void flushBatches(float clipX, float clipY, float clipW, float clipH)
  {
    flush(solidBatch_, 0, 0);
    if (!meshBatch_.empty() || !wireBatch_.empty()) {
      glEnable(GL_SCISSOR_TEST);
      glScissor(static_cast<GLint>(clipX * density_),
                static_cast<GLint>((height_ - clipY - clipH) * density_),
                static_cast<GLsizei>(clipW * density_),
                static_cast<GLsizei>(clipH * density_));
      glEnable(GL_DEPTH_TEST);
      glDepthFunc(GL_LESS);
      glDepthMask(GL_TRUE);
      flush(meshBatch_, 0, 0);
      glDepthFunc(GL_LEQUAL);
      flush(wireBatch_, 0, 0);
      glDisable(GL_DEPTH_TEST);
      glDisable(GL_SCISSOR_TEST);
    }
    flush(iconBatch_, iconAtlas_, 1);
    flush(textBatch_, fontTexture_, 2);
  }

  void rect(float x, float y, float w, float h, Color color)
  {
    pushQuad(solidBatch_, x, y, x + w, y + h, 0, 0, 0, 0, color);
  }

  void line(float x0, float y0, float x1, float y1, float thickness, Color color)
  {
    const float dx = x1 - x0, dy = y1 - y0;
    const float length = std::max(0.001f, std::sqrt(dx * dx + dy * dy));
    const float nx = -dy / length * thickness * 0.5f;
    const float ny = dx / length * thickness * 0.5f;
    const Vertex a{x0 + nx, y0 + ny, 0.0f, 0.0f, 0.0f, color};
    const Vertex b{x1 + nx, y1 + ny, 0.0f, 0.0f, 0.0f, color};
    const Vertex c{x1 - nx, y1 - ny, 0.0f, 0.0f, 0.0f, color};
    const Vertex d{x0 - nx, y0 - ny, 0.0f, 0.0f, 0.0f, color};
    solidBatch_.insert(solidBatch_.end(), {a, b, c, a, c, d});
  }

  void meshLine(float x0, float y0, float z0, float x1, float y1, float z1,
                float thickness, Color color)
  {
    const float dx = x1 - x0, dy = y1 - y0;
    const float length = std::max(0.001f, std::sqrt(dx * dx + dy * dy));
    const float nx = -dy / length * thickness * 0.5f;
    const float ny = dx / length * thickness * 0.5f;
    constexpr float depthBias = 0.0015f;
    const Vertex a{x0 + nx, y0 + ny, z0 - depthBias, 0.0f, 0.0f, color};
    const Vertex b{x1 + nx, y1 + ny, z1 - depthBias, 0.0f, 0.0f, color};
    const Vertex c{x1 - nx, y1 - ny, z1 - depthBias, 0.0f, 0.0f, color};
    const Vertex d{x0 - nx, y0 - ny, z0 - depthBias, 0.0f, 0.0f, color};
    wireBatch_.insert(wireBatch_.end(), {a, b, c, a, c, d});
  }

  void depthTriangle(float x0, float y0, float z0,
                     float x1, float y1, float z1,
                     float x2, float y2, float z2, Color color)
  {
    meshBatch_.insert(meshBatch_.end(), {
        Vertex{x0, y0, z0, 0.0f, 0.0f, color},
        Vertex{x1, y1, z1, 0.0f, 0.0f, color},
        Vertex{x2, y2, z2, 0.0f, 0.0f, color}});
  }

  void icon(const std::string &name, float x, float y, float size, Color tint)
  {
    const auto it = iconUvs_.find(name);
    if (it == iconUvs_.end() || iconAtlas_ == 0) return;
    const IconUv &uv = it->second;
    pushQuad(iconBatch_, x, y, x + size, y + size,
             uv.u0, uv.v0, uv.u1, uv.v1, tint);
  }

  void text(const std::string &value, float x, float y, float size, Color color)
  {
    if (!fontTexture_) return;
    const float scale = size / 22.0f;
    float penX = x, penY = y;
    for (unsigned char ch : value) {
      if (ch < 32 || ch > 127) ch = '?';
      stbtt_aligned_quad q{};
      stbtt_GetBakedQuad(glyphs_, kFontAtlas, kFontAtlas, ch - 32, &penX, &penY, &q, 1);
      const Vertex a{q.x0 * scale + x * (1.0f - scale),
                     q.y0 * scale + y * (1.0f - scale), 0.0f, q.s0, q.t0, color};
      const Vertex b{q.x1 * scale + x * (1.0f - scale),
                     q.y0 * scale + y * (1.0f - scale), 0.0f, q.s1, q.t0, color};
      const Vertex c{q.x1 * scale + x * (1.0f - scale),
                     q.y1 * scale + y * (1.0f - scale), 0.0f, q.s1, q.t1, color};
      const Vertex d{q.x0 * scale + x * (1.0f - scale),
                     q.y1 * scale + y * (1.0f - scale), 0.0f, q.s0, q.t1, color};
      textBatch_.insert(textBatch_.end(), {a, b, c, a, c, d});
    }
  }

  void drawScene(float cx, float cy, float viewportSize,
                  const autocraft::OrbitCamera &camera,
                  const std::vector<autocraft::Object> &objects,
                  autocraft::ObjectId selectedObject)
  {
    const float focal = viewportSize * 0.9f;
    auto depthToNdc = [](float depth) {
      constexpr float nearValue = 0.1f, farValue = 100.0f;
      const float normalized = std::clamp((depth - nearValue) / (farValue - nearValue),
                                          0.0f, 1.0f);
      return normalized * 2.0f - 1.0f;
    };

    // Perspective ground grid on the XZ plane (Y is up). The grid follows the
    // camera target while remaining anchored to world coordinates.
    constexpr int gridHalfExtent = 16;
    const int gridCenterX = static_cast<int>(std::floor(camera.target.x));
    const int gridCenterZ = static_cast<int>(std::floor(camera.target.z));
    for (int i = -gridHalfExtent; i <= gridHalfExtent; ++i) {
      const float gx = static_cast<float>(gridCenterX + i);
      const float gz = static_cast<float>(gridCenterZ + i);
      const auto x0 = camera.project({gx, 0.0f, camera.target.z - gridHalfExtent},
                                     cx, cy, focal);
      const auto x1 = camera.project({gx, 0.0f, camera.target.z + gridHalfExtent},
                                     cx, cy, focal);
      const auto z0 = camera.project({camera.target.x - gridHalfExtent, 0.0f, gz},
                                     cx, cy, focal);
      const auto z1 = camera.project({camera.target.x + gridHalfExtent, 0.0f, gz},
                                     cx, cy, focal);
      const Color xColor = (gridCenterX + i == 0) ? rgb(0xC87575, 190) : rgb(0x536171, 105);
      const Color zColor = (gridCenterZ + i == 0) ? rgb(0x6F9BD2, 190) : rgb(0x536171, 105);
      if (x0.visible && x1.visible) {
        meshLine(x0.x, x0.y, depthToNdc(x0.depth),
                 x1.x, x1.y, depthToNdc(x1.depth), 1.0f, xColor);
      }
      if (z0.visible && z1.visible) {
        meshLine(z0.x, z0.y, depthToNdc(z0.depth),
                 z1.x, z1.y, depthToNdc(z1.depth), 1.0f, zColor);
      }
    }
    const auto y0 = camera.project({0.0f, 0.0f, 0.0f}, cx, cy, focal);
    const auto y1 = camera.project({0.0f, 3.0f, 0.0f}, cx, cy, focal);
    if (y0.visible && y1.visible) {
      meshLine(y0.x, y0.y, depthToNdc(y0.depth),
               y1.x, y1.y, depthToNdc(y1.depth), 2.0f, rgb(0x70BF8B, 210));
    }

    if (objects.empty()) {
      text("EMPTY SCENE  •  TAP + TO CREATE A MESH",
           cx - 112.0f, cy, 9, rgb(0x8293A7));
      return;
    }
    auto depthToNdc = [](float depth) {
      constexpr float nearValue = 0.1f, farValue = 100.0f;
      const float normalized = std::clamp((depth - nearValue) / (farValue - nearValue),
                                          0.0f, 1.0f);
      return normalized * 2.0f - 1.0f;
    };

    for (const autocraft::Object &object : objects) {
      const auto &mesh = object.mesh;
      if (mesh.positions_m.empty() || mesh.triangles.empty()) continue;

      std::vector<std::array<float, 2>> projected(mesh.positions_m.size());
      std::vector<autocraft::Vec3> worldPositions(mesh.positions_m.size());
      std::vector<float> projectedDepth(mesh.positions_m.size(), 1.0f);
      std::vector<bool> visible(mesh.positions_m.size(), false);

      for (std::size_t i = 0; i < mesh.positions_m.size(); ++i) {
        const autocraft::Vec3 &source = mesh.positions_m[i];
        const autocraft::Transform &transform = object.transform;
        float x = source.x * transform.scale.x;
        float y = source.y * transform.scale.y;
        float z = source.z * transform.scale.z;
        const float rx = transform.rotation_euler_rad.x;
        const float ry = transform.rotation_euler_rad.y;
        const float rz = transform.rotation_euler_rad.z;
        const float sx = std::sin(rx), cxr = std::cos(rx);
        const float sy = std::sin(ry), cyr = std::cos(ry);
        const float sz = std::sin(rz), czr = std::cos(rz);
        const float y1 = y * cxr - z * sx;
        const float z1 = y * sx + z * cxr;
        const float x2 = x * cyr + z1 * sy;
        const float z2 = -x * sy + z1 * cyr;
        const float x3 = x2 * czr - y1 * sz;
        const float y3 = x2 * sz + y1 * czr;
        x = x3 + transform.translation_m.x;
        y = y3 + transform.translation_m.y;
        z = z2 + transform.translation_m.z;
        worldPositions[i] = {x, y, z};

        const auto point = camera.project({x, y, z}, cx, cy, focal);
        if (!point.visible) continue;
        projected[i] = {point.x, point.y};
        projectedDepth[i] = depthToNdc(point.depth);
        visible[i] = true;
      }

      const std::uint32_t colorCode = static_cast<std::uint32_t>(object.id % 3);
      const bool selected = object.id == selectedObject;
      const Color baseColor = selected ? rgb(0x5FADEB)
                               : colorCode == 0 ? rgb(0x75AEDD)
                               : colorCode == 1 ? rgb(0x79B99A)
                                                : rgb(0xA58DD1);
      constexpr float lightX = 0.36f, lightY = 0.54f, lightZ = 0.76f;

      // Fill triangle surfaces with basic Lambert lighting and depth testing.
      for (std::size_t i = 0; i + 2 < mesh.triangles.size(); i += 3) {
        const std::uint32_t ia = mesh.triangles[i];
        const std::uint32_t ib = mesh.triangles[i + 1];
        const std::uint32_t ic = mesh.triangles[i + 2];
        if (ia >= projected.size() || ib >= projected.size() || ic >= projected.size() ||
            !visible[ia] || !visible[ib] || !visible[ic]) continue;
        const autocraft::Vec3 &a = worldPositions[ia];
        const autocraft::Vec3 &b = worldPositions[ib];
        const autocraft::Vec3 &c = worldPositions[ic];
        const float ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
        const float vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
        const float nx = uy * vz - uz * vy;
        const float ny = uz * vx - ux * vz;
        const float nz = ux * vy - uy * vx;
        const float normalLength = std::sqrt(nx * nx + ny * ny + nz * nz);
        const float diffuse = normalLength > 1.0e-6f
            ? std::max(0.0f, (nx * lightX + ny * lightY + nz * lightZ) / normalLength)
            : 0.0f;
        const float shade = 0.24f + diffuse * 0.76f;
        const Color faceColor{
            static_cast<GLubyte>(baseColor.r * shade),
            static_cast<GLubyte>(baseColor.g * shade),
            static_cast<GLubyte>(baseColor.b * shade), 255};
        const auto &pa = projected[ia];
        const auto &pb = projected[ib];
        const auto &pc = projected[ic];
        depthTriangle(pa[0], pa[1], projectedDepth[ia],
                      pb[0], pb[1], projectedDepth[ib],
                      pc[0], pc[1], projectedDepth[ic], faceColor);
      }

      std::set<std::pair<std::uint32_t, std::uint32_t>> edges;
      for (std::size_t i = 0; i + 2 < mesh.triangles.size(); i += 3) {
        const std::uint32_t a = mesh.triangles[i];
        const std::uint32_t b = mesh.triangles[i + 1];
        const std::uint32_t c = mesh.triangles[i + 2];
        if (a >= projected.size() || b >= projected.size() || c >= projected.size()) continue;
        edges.emplace(std::min(a, b), std::max(a, b));
        edges.emplace(std::min(b, c), std::max(b, c));
        edges.emplace(std::min(c, a), std::max(c, a));
      }
      const Color edgeColor = selected ? rgb(0xD0ECFF) : rgb(0xD2DFEA);
      for (const auto &edge : edges) {
        if (!visible[edge.first] || !visible[edge.second]) continue;
        const auto &a = projected[edge.first];
        const auto &b = projected[edge.second];
        meshLine(a[0], a[1], projectedDepth[edge.first],
                 b[0], b[1], projectedDepth[edge.second],
                 selected ? 2.3f : 1.2f, edgeColor);
      }

      if (selected) {
        auto projectWorld = [&](float wx, float wy, float wz,
                                float *sx, float *sy, float *sz) {
          const auto point = camera.project({wx, wy, wz}, cx, cy, focal);
          if (!point.visible) return false;
          *sx = point.x;
          *sy = point.y;
          *sz = depthToNdc(point.depth);
          return true;
        };
        const auto &origin = object.transform.translation_m;
        float ox = 0, oy = 0, oz = 0;
        float xx = 0, xy = 0, xz = 0, yx = 0, yy = 0, yz = 0, zx = 0, zy = 0, zz = 0;
        if (projectWorld(origin.x, origin.y, origin.z, &ox, &oy, &oz) &&
            projectWorld(origin.x + 0.48f, origin.y, origin.z, &xx, &xy, &xz) &&
            projectWorld(origin.x, origin.y + 0.48f, origin.z, &yx, &yy, &yz) &&
            projectWorld(origin.x, origin.y, origin.z + 0.48f, &zx, &zy, &zz)) {
          meshLine(ox, oy, oz, xx, xy, xz, 2.6f, rgb(0xF07878));
          meshLine(ox, oy, oz, yx, yy, yz, 2.6f, rgb(0x77D6A4));
          meshLine(ox, oy, oz, zx, zy, zz, 2.6f, rgb(0x77AFFF));
        }
      }
    }
  }

  void loadFont()
  {
    const char *paths[] = {
        "/system/fonts/Roboto-Regular.ttf",
        "/system/fonts/RobotoStatic-Regular.ttf",
        "/system/fonts/DroidSans.ttf"
    };
    std::vector<unsigned char> data;
    for (const char *path : paths) {
      FILE *file = std::fopen(path, "rb");
      if (!file) continue;
      std::fseek(file, 0, SEEK_END);
      const long length = std::ftell(file);
      std::rewind(file);
      if (length > 0) {
        data.resize(static_cast<size_t>(length));
        std::fread(data.data(), 1, data.size(), file);
      }
      std::fclose(file);
      if (!data.empty()) break;
    }
    if (data.empty()) {
      LOGE("No system font found; icon-only fallback enabled");
      return;
    }
    std::vector<unsigned char> bitmap(kFontAtlas * kFontAtlas, 0);
    const int result = stbtt_BakeFontBitmap(data.data(), 0, 22.0f, bitmap.data(),
                                            kFontAtlas, kFontAtlas, 32, 96, glyphs_);
    if (result <= 0) {
      LOGE("Failed to bake system font atlas");
      return;
    }
    glGenTextures(1, &fontTexture_);
    glBindTexture(GL_TEXTURE_2D, fontTexture_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, kFontAtlas, kFontAtlas, 0,
                 GL_RED, GL_UNSIGNED_BYTE, bitmap.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  }

  void loadIcons(AAssetManager *assets)
  {
    if (!assets) return;
    const char *names[] = {
        "box", "move-3d", "rotate-3d", "scaling", "hand", "undo-2", "redo-2",
        "layers-2", "play", "pause", "pencil", "settings-2", "camera",
        "grid-3x3", "folder-open", "save", "plus", "minus", "maximize-2",
        "eye", "eye-off", "sliders-horizontal", "brush", "eraser", "scissors",
        "spline", "sun", "video", "image"
    };
    constexpr int iconSize = 48;
    constexpr int columns = 8;
    constexpr int maxRows = 4;
    constexpr int atlasWidth = columns * iconSize;
    constexpr int atlasHeight = maxRows * iconSize;
    std::vector<unsigned char> atlas(atlasWidth * atlasHeight * 4, 0);
    NSVGrasterizer *rasterizer = nsvgCreateRasterizer();
    if (!rasterizer) return;
    int slot = 0;
    for (const char *name : names) {
      const std::string path = std::string("lucide/") + name + ".svg";
      AAsset *asset = AAssetManager_open(assets, path.c_str(), AASSET_MODE_BUFFER);
      if (!asset) continue;
      const off_t length = AAsset_getLength(asset);
      std::string svg(static_cast<size_t>(length), '\0');
      AAsset_read(asset, svg.data(), static_cast<size_t>(length));
      AAsset_close(asset);
      size_t pos = 0;
      while ((pos = svg.find("currentColor", pos)) != std::string::npos) {
        svg.replace(pos, 12, "#FFFFFF");
        pos += 7;
      }
      NSVGimage *image = nsvgParse(svg.data(), "px", 96.0f);
      if (!image) continue;
      std::vector<unsigned char> pixels(iconSize * iconSize * 4, 0);
      nsvgRasterize(rasterizer, image, 0, 0, 2.0f, pixels.data(),
                    iconSize, iconSize, iconSize * 4);
      nsvgDelete(image);

      const int column = slot % columns;
      const int row = slot / columns;
      for (int y = 0; y < iconSize; ++y) {
        const size_t dst = (static_cast<size_t>(row * iconSize + y) * atlasWidth +
                            column * iconSize) * 4;
        std::memcpy(atlas.data() + dst, pixels.data() + static_cast<size_t>(y) * iconSize * 4,
                    iconSize * 4);
      }
      const float invW = 1.0f / atlasWidth;
      const float invH = 1.0f / atlasHeight;
      iconUvs_[name] = {
          column * iconSize * invW + 0.5f * invW,
          row * iconSize * invH + 0.5f * invH,
          (column + 1) * iconSize * invW - 0.5f * invW,
          (row + 1) * iconSize * invH - 0.5f * invH
      };
      ++slot;
    }
    nsvgDeleteRasterizer(rasterizer);
    if (slot == 0) return;
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glGenTextures(1, &iconAtlas_);
    glBindTexture(GL_TEXTURE_2D, iconAtlas_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, atlasWidth, atlasHeight, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, atlas.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    LOGI("Loaded %d Lucide SVG icons into one atlas", slot);
  }
};

struct EditorState {
  autocraft::Engine engine;
  std::vector<autocraft::Object> sceneObjects;
  int activeTool = 3;
  int cubeCounter = 0;
  bool playing = false;
  bool primitiveMenuOpen = false;
  bool dragging = false;
  bool pointerInViewport = false;
  bool pointerMoved = false;
  float downX = 0, downY = 0;
  float lastX = 0, lastY = 0;
  float downCameraYaw = 0.65f, downCameraPitch = 0.35f;
  float pinchStartDistance = 1.0f;
  float pinchStartCameraDistance = 4.5f;
  float pinchStartMidX = 0.0f, pinchStartMidY = 0.0f;
  autocraft::OrbitCamera camera;
  autocraft::Vec3 pinchStartCameraTarget{};
  bool pinching = false;
  autocraft::ObjectId selectedObject = 0;
  autocraft::ObjectId gestureObject = 0;
  autocraft::Transform gestureStartTransform;
  autocraft::Transform gesturePreviewTransform;
  bool gesturePreviewActive = false;
  std::string status = "READY";

  void refreshScene()
  {
    const autocraft::Status result = engine.get_scene_objects(&sceneObjects);
    if (!result.ok()) {
      status = result.message();
      return;
    }
    if (selectedObject != 0 &&
        std::none_of(sceneObjects.begin(), sceneObjects.end(),
                     [&](const autocraft::Object &item) { return item.id == selectedObject; })) {
      selectedObject = 0;
    }
  }

  bool pickObject(float x, float y, float width, float height,
                  autocraft::ObjectId *outId) const
  {
    if (!outId) return false;
    const float timeline = std::min(104.0f, height * 0.22f);
    const float inspector = width >= 720.0f ? 206.0f : 0.0f;
    const float vx = 58.0f, vy = 54.0f;
    const float vw = std::max(80.0f, width - 58.0f - inspector);
    const float vh = std::max(80.0f, height - 54.0f - timeline);
    const float cx = vx + vw * 0.5f;
    const float cy = vy + vh * 0.48f;
    const float focal = std::min(vw, vh) * 0.9f;
    float nearestDepth = std::numeric_limits<float>::infinity();
    autocraft::ObjectId bestId = 0;

    for (const auto &object : sceneObjects) {
      const auto &mesh = object.mesh;
      if (mesh.positions_m.empty() || mesh.triangles.size() < 3) continue;
      std::vector<std::array<float, 2>> projected(mesh.positions_m.size());
      std::vector<float> depths(mesh.positions_m.size(), 1.0f);
      std::vector<bool> visible(mesh.positions_m.size(), false);

      for (std::size_t i = 0; i < mesh.positions_m.size(); ++i) {
        const auto &source = mesh.positions_m[i];
        float px = source.x * object.transform.scale.x;
        float py = source.y * object.transform.scale.y;
        float pz = source.z * object.transform.scale.z;
        const auto &r = object.transform.rotation_euler_rad;
        const float sx = std::sin(r.x), cxr = std::cos(r.x);
        const float sy = std::sin(r.y), cyr = std::cos(r.y);
        const float sz = std::sin(r.z), czr = std::cos(r.z);
        const float y1 = py * cxr - pz * sx;
        const float z1 = py * sx + pz * cxr;
        const float x2 = px * cyr + z1 * sy;
        const float z2 = -px * sy + z1 * cyr;
        const float x3 = x2 * czr - y1 * sz;
        const float y3 = x2 * sz + y1 * czr;
        px = x3 + object.transform.translation_m.x;
        py = y3 + object.transform.translation_m.y;
        pz = z2 + object.transform.translation_m.z;

        const auto point = camera.project({px, py, pz}, cx, cy, focal);
        if (!point.visible) continue;
        projected[i] = {point.x, point.y};
        const float normalized = std::clamp((point.depth - 0.1f) / (100.0f - 0.1f),
                                            0.0f, 1.0f);
        depths[i] = normalized * 2.0f - 1.0f;
        visible[i] = true;
      }

      // Test the actual projected triangles, not the object's broad screen bounds.
      for (std::size_t i = 0; i + 2 < mesh.triangles.size(); i += 3) {
        const std::uint32_t ia = mesh.triangles[i];
        const std::uint32_t ib = mesh.triangles[i + 1];
        const std::uint32_t ic = mesh.triangles[i + 2];
        if (ia >= projected.size() || ib >= projected.size() || ic >= projected.size() ||
            !visible[ia] || !visible[ib] || !visible[ic]) continue;
        const auto &a = projected[ia];
        const auto &b = projected[ib];
        const auto &c = projected[ic];
        const float denominator = (b[1] - c[1]) * (a[0] - c[0]) +
                                  (c[0] - b[0]) * (a[1] - c[1]);
        if (std::fabs(denominator) < 1.0e-5f) continue;
        const float wa = ((b[1] - c[1]) * (x - c[0]) +
                          (c[0] - b[0]) * (y - c[1])) / denominator;
        const float wb = ((c[1] - a[1]) * (x - c[0]) +
                          (a[0] - c[0]) * (y - c[1])) / denominator;
        const float wc = 1.0f - wa - wb;
        // A small negative tolerance makes thin triangle edges easier to tap.
        if (wa < -0.035f || wb < -0.035f || wc < -0.035f) continue;
        const float depth = wa * depths[ia] + wb * depths[ib] + wc * depths[ic];
        if (depth < nearestDepth) {
          nearestDepth = depth;
          bestId = object.id;
        }
      }
    }
    *outId = bestId;
    return bestId != 0;
  }

  void updateGesturePreview(float dx, float dy)
  {
    if (!gestureObject || activeTool > 2) return;
    gesturePreviewTransform = gestureStartTransform;
    if (activeTool == 0) {
      gesturePreviewTransform.translation_m.x += dx * 0.01f;
      gesturePreviewTransform.translation_m.y -= dy * 0.01f;
    }
    else if (activeTool == 1) {
      gesturePreviewTransform.rotation_euler_rad.x += dy * 0.012f;
      gesturePreviewTransform.rotation_euler_rad.z += dx * 0.012f;
    }
    else {
      const float factor = std::clamp(std::exp(dx * 0.01f), 0.05f, 20.0f);
      gesturePreviewTransform.scale.x = std::clamp(gestureStartTransform.scale.x * factor, 0.05f, 20.0f);
      gesturePreviewTransform.scale.y = std::clamp(gestureStartTransform.scale.y * factor, 0.05f, 20.0f);
      gesturePreviewTransform.scale.z = std::clamp(gestureStartTransform.scale.z * factor, 0.05f, 20.0f);
    }
    for (auto &object : sceneObjects) {
      if (object.id == gestureObject) {
        object.transform = gesturePreviewTransform;
        gesturePreviewActive = true;
        break;
      }
    }
    static const char *names[] = {"MOVING", "ROTATING", "SCALING"};
    status = names[activeTool];
  }

  void commitGesture()
  {
    if (!gesturePreviewActive || !gestureObject) return;
    const autocraft::Status result = engine.set_transform(gestureObject, gesturePreviewTransform);
    status = result.ok() ? (activeTool == 0 ? "MOVE APPLIED" :
                            activeTool == 1 ? "ROTATION APPLIED" : "SCALE APPLIED")
                         : result.message();
    gesturePreviewActive = false;
    gestureObject = 0;
    refreshScene();
  }

  void cancelGesture()
  {
    gesturePreviewActive = false;
    gestureObject = 0;
    refreshScene();
  }

  bool saveProject(const std::string &path)
  {
    std::vector<std::uint8_t> bytes;
    const autocraft::Status encoded = autocraft::serialize_project(sceneObjects, &bytes);
    if (!encoded.ok()) {
      status = "SAVE FAILED: " + encoded.message();
      return false;
    }
    const std::string temporaryPath = path + ".tmp";
    {
      std::ofstream output(temporaryPath, std::ios::binary | std::ios::trunc);
      if (!output || !bytes.empty() &&
              !output.write(reinterpret_cast<const char *>(bytes.data()),
                            static_cast<std::streamsize>(bytes.size()))) {
        status = "SAVE FAILED: STORAGE WRITE";
        output.close();
        std::remove(temporaryPath.c_str());
        return false;
      }
      output.flush();
      if (!output) {
        status = "SAVE FAILED: STORAGE FLUSH";
        output.close();
        std::remove(temporaryPath.c_str());
        return false;
      }
    }
    if (std::rename(temporaryPath.c_str(), path.c_str()) != 0) {
      status = "SAVE FAILED: STORAGE RENAME";
      std::remove(temporaryPath.c_str());
      return false;
    }
    status = "PROJECT SAVED";
    return true;
  }

  bool openProject(const std::string &path)
  {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) {
      status = "NO SAVED PROJECT";
      return false;
    }
    const std::streamoff fileSize = input.tellg();
    if (fileSize < 16 ||
        static_cast<std::uint64_t>(fileSize) > autocraft::Limits::kMaxProjectBytes) {
      status = "OPEN FAILED: INVALID FILE SIZE";
      return false;
    }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(fileSize));
    input.seekg(0, std::ios::beg);
    if (!input.read(reinterpret_cast<char *>(bytes.data()),
                    static_cast<std::streamsize>(bytes.size()))) {
      status = "OPEN FAILED: INCOMPLETE READ";
      return false;
    }
    std::vector<autocraft::Object> loadedObjects;
    const autocraft::Status decoded = autocraft::deserialize_project(bytes, &loadedObjects);
    if (!decoded.ok()) {
      status = "OPEN FAILED: " + decoded.message();
      return false;
    }
    const autocraft::Status replaced = engine.replace_scene(std::move(loadedObjects));
    if (!replaced.ok()) {
      status = "OPEN FAILED: " + replaced.message();
      return false;
    }
    gestureObject = 0;
    gesturePreviewActive = false;
    refreshScene();
    selectedObject = sceneObjects.empty() ? 0 : sceneObjects.front().id;
    cubeCounter = static_cast<int>(sceneObjects.size());
    status = "PROJECT OPENED";
    return true;
  }

  void addPrimitive(autocraft::PrimitiveKind kind)
  {
    const char *baseName = "Object";
    switch (kind) {
      case autocraft::PrimitiveKind::Cube: baseName = "Cube"; break;
      case autocraft::PrimitiveKind::Plane: baseName = "Plane"; break;
      case autocraft::PrimitiveKind::Sphere: baseName = "Sphere"; break;
      case autocraft::PrimitiveKind::Cylinder: baseName = "Cylinder"; break;
      case autocraft::PrimitiveKind::Cone: baseName = "Cone"; break;
    }
    autocraft::ObjectId id = 0;
    const std::string name = std::string(baseName) + " " + std::to_string(++cubeCounter);
    const autocraft::Status result = engine.create_primitive(kind, 1.0f, name, &id);
    status = result.ok() ? "CREATED " + name : result.message();
    if (result.ok()) {
      selectedObject = id;
      refreshScene();
    }
  }

  void addCube()
  {
    addPrimitive(autocraft::PrimitiveKind::Cube);
  }
  void undo()
  {
    const auto result = engine.undo();
    status = result.ok() ? "UNDO" : result.message();
    if (result.ok()) refreshScene();
  }
  void redo()
  {
    const auto result = engine.redo();
    status = result.ok() ? "REDO" : result.message();
    if (result.ok()) refreshScene();
  }
};

struct NativeApp {
  android_app *app = nullptr;
  EditorState state;
  NativeUiRenderer ui;
  EGLDisplay display = EGL_NO_DISPLAY;
  EGLSurface surface = EGL_NO_SURFACE;
  EGLContext context = EGL_NO_CONTEXT;
  float density = 1.0f;

  bool createSurface()
  {
    if (!app->window) return false;
    display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY || !eglInitialize(display, nullptr, nullptr)) {
      LOGE("EGL display initialization failed");
      return false;
    }
    const EGLint configAttributes[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT_KHR,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8, EGL_DEPTH_SIZE, 16, EGL_NONE
    };
    EGLConfig config = nullptr;
    EGLint count = 0;
    if (!eglChooseConfig(display, configAttributes, &config, 1, &count) || count == 0) {
      LOGE("No compatible EGLConfig");
      return false;
    }
    EGLint format = 0;
    eglGetConfigAttrib(display, config, EGL_NATIVE_VISUAL_ID, &format);
    ANativeWindow_setBuffersGeometry(app->window, 0, 0, format);
    surface = eglCreateWindowSurface(display, config, app->window, nullptr);
    const EGLint contextAttributes[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    context = eglCreateContext(display, config, EGL_NO_CONTEXT, contextAttributes);
    if (surface == EGL_NO_SURFACE || context == EGL_NO_CONTEXT ||
        !eglMakeCurrent(display, surface, surface, context)) {
      LOGE("EGL surface/context creation failed");
      destroySurface();
      return false;
    }
    eglSwapInterval(display, 1);
    const int densityDpi = AConfiguration_getDensity(app->config);
    density = densityDpi > 0 ? static_cast<float>(densityDpi) / 160.0f : 1.0f;
    if (!ui.initialize(app->activity->assetManager)) {
      LOGE("Native UI renderer initialization failed");
      return false;
    }
    return true;
  }

  void destroySurface()
  {
    if (display != EGL_NO_DISPLAY) {
      eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
      if (surface != EGL_NO_SURFACE) eglDestroySurface(display, surface);
      if (context != EGL_NO_CONTEXT) eglDestroyContext(display, context);
      eglTerminate(display);
    }
    display = EGL_NO_DISPLAY;
    surface = EGL_NO_SURFACE;
    context = EGL_NO_CONTEXT;
  }

  void render()
  {
    if (display == EGL_NO_DISPLAY || surface == EGL_NO_SURFACE ||
        context == EGL_NO_CONTEXT) return;
    if (!eglMakeCurrent(display, surface, surface, context)) return;
    const float width = static_cast<float>(ANativeWindow_getWidth(app->window));
    const float height = static_cast<float>(ANativeWindow_getHeight(app->window));
    ui.render(width, height, density, state.sceneObjects, state.selectedObject,
              state.activeTool, state.playing, state.camera,
              state.primitiveMenuOpen, state.status);
    if (!eglSwapBuffers(display, surface)) {
      const EGLint error = eglGetError();
      if (error == EGL_CONTEXT_LOST) {
        destroySurface();
      }
    }
  }

  void tap(float x, float y)
  {
    const float width = static_cast<float>(ANativeWindow_getWidth(app->window)) / density;
    const float height = static_cast<float>(ANativeWindow_getHeight(app->window)) / density;
    const float menuX = std::max(62.0f, width - 286.0f);
    if (state.primitiveMenuOpen && y >= 56.0f && y < 104.0f &&
        x >= menuX + 8.0f && x < menuX + 270.0f) {
      const int index = std::clamp(static_cast<int>((x - (menuX + 8.0f)) / 53.0f), 0, 4);
      const autocraft::PrimitiveKind kinds[] = {
          autocraft::PrimitiveKind::Cube, autocraft::PrimitiveKind::Plane,
          autocraft::PrimitiveKind::Sphere, autocraft::PrimitiveKind::Cylinder,
          autocraft::PrimitiveKind::Cone};
      state.addPrimitive(kinds[index]);
      state.primitiveMenuOpen = false;
      return;
    }
    state.primitiveMenuOpen = false;
    if (y < 54.0f) {
      if (x > width - 58.0f) state.primitiveMenuOpen = true;
      else if (x > width - 99.0f) state.redo();
      else if (x > width - 140.0f) state.undo();
      else if (x > width - 181.0f) {
        const std::string path = std::string(app->activity->internalDataPath ?
            app->activity->internalDataPath : ".") + "/autocraft_project.acp";
        state.saveProject(path);
      }
      else if (x > width - 222.0f) {
        const std::string path = std::string(app->activity->internalDataPath ?
            app->activity->internalDataPath : ".") + "/autocraft_project.acp";
        state.openProject(path);
      }
      return;
    }
    if (x < 58.0f && y < height - 104.0f) {
      state.activeTool = std::clamp(static_cast<int>((y - 64.0f) / 47.0f), 0, 7);
      static const char *names[] = {"MOVE", "ROTATE", "SCALE", "NAVIGATE",
                                    "DRAW NOT READY", "SCULPT NOT READY",
                                    "ERASE NOT READY", "LAYERS NOT READY"};
      state.status = names[state.activeTool];
      return;
    }
    if (y > height - 104.0f && x < 48.0f) {
      state.playing = !state.playing;
      state.status = state.playing ? "PLAYING" : "PAUSED";
      return;
    }
    if (state.selectedObject != 0) {
      const auto it = std::find_if(state.sceneObjects.begin(), state.sceneObjects.end(),
          [&](const autocraft::Object &item) { return item.id == state.selectedObject; });
      state.status = it == state.sceneObjects.end() ? "NO OBJECT SELECTED" : "SELECTED " + it->name;
    }
    else {
      state.status = "NO OBJECT SELECTED";
    }
  }
};

static void onAppCommand(android_app *app, int32_t command)
{
  auto *native = static_cast<NativeApp *>(app->userData);
  if (!native) return;
  switch (command) {
    case APP_CMD_INIT_WINDOW:
      native->createSurface();
      break;
    case APP_CMD_TERM_WINDOW:
      native->ui.shutdown();
      native->destroySurface();
      break;
    case APP_CMD_WINDOW_RESIZED:
    case APP_CMD_CONTENT_RECT_CHANGED:
      break;
    default:
      break;
  }
}

static int32_t onInputEvent(android_app *app, AInputEvent *event)
{
  auto *native = static_cast<NativeApp *>(app->userData);
  if (!native || !event) return 0;
  if (AInputEvent_getType(event) != AINPUT_EVENT_TYPE_MOTION) return 0;
  const int action = AMotionEvent_getAction(event) & AMOTION_EVENT_ACTION_MASK;
  const float x = AMotionEvent_getX(event, 0) / native->density;
  const float y = AMotionEvent_getY(event, 0) / native->density;
  const float width = static_cast<float>(ANativeWindow_getWidth(app->window)) / native->density;
  const float height = static_cast<float>(ANativeWindow_getHeight(app->window)) / native->density;
  const float timeline = std::min(104.0f, height * 0.22f);
  const float inspector = width >= 720.0f ? 206.0f : 0.0f;

  const size_t pointerCount = AMotionEvent_getPointerCount(event);

  if (action == AMOTION_EVENT_ACTION_POINTER_DOWN && pointerCount >= 2) {
    auto &state = native->state;
    const float x0 = AMotionEvent_getX(event, 0) / native->density;
    const float y0 = AMotionEvent_getY(event, 0) / native->density;
    const float x1 = AMotionEvent_getX(event, 1) / native->density;
    const float y1 = AMotionEvent_getY(event, 1) / native->density;
    const float dx = x1 - x0, dy = y1 - y0;
    state.pinchStartDistance = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
    state.pinchStartCameraDistance = state.camera.distance;
    state.pinchStartMidX = (x0 + x1) * 0.5f;
    state.pinchStartMidY = (y0 + y1) * 0.5f;
    state.pinchStartCameraTarget = state.camera.target;
    state.pointerInViewport = (x0 + x1) * 0.5f >= 58.0f &&
        (x0 + x1) * 0.5f < width - inspector &&
        (y0 + y1) * 0.5f >= 54.0f &&
        (y0 + y1) * 0.5f < height - timeline;
    state.pinching = state.pointerInViewport;
    state.pointerMoved = state.pointerInViewport;
    state.gestureObject = 0;
    if (state.gesturePreviewActive) state.cancelGesture();
    state.status = "CAMERA ZOOM";
    return 1;
  }

  if (action == AMOTION_EVENT_ACTION_DOWN) {
    auto &state = native->state;
    state.downX = state.lastX = x;
    state.downY = state.lastY = y;
    state.downCameraYaw = state.camera.yaw;
    state.downCameraPitch = state.camera.pitch;
    state.dragging = true;
    state.pointerMoved = false;
    const float menuX = std::max(62.0f, width - 286.0f);
    const bool overPrimitiveMenu = state.primitiveMenuOpen &&
        x >= menuX && x < menuX + 278.0f && y >= 56.0f && y < 104.0f;
    state.pointerInViewport = !overPrimitiveMenu &&
        x >= 58.0f && x < width - inspector &&
        y >= 54.0f && y < height - timeline;
    state.gestureObject = 0;
    state.gesturePreviewActive = false;

    if (state.pointerInViewport) {
      autocraft::ObjectId picked = 0;
      state.pickObject(x, y, width, height, &picked);
      state.selectedObject = picked;
      if (picked != 0) {
        const auto it = std::find_if(state.sceneObjects.begin(), state.sceneObjects.end(),
            [&](const autocraft::Object &item) { return item.id == picked; });
        if (it != state.sceneObjects.end()) {
          state.gestureObject = picked;
          state.gestureStartTransform = it->transform;
          state.gesturePreviewTransform = it->transform;
          state.status = "SELECTED " + it->name;
        }
      }
      else {
        state.status = "NO OBJECT SELECTED";
      }
    }
    return 1;
  }

  if (action == AMOTION_EVENT_ACTION_MOVE && native->state.pinching && pointerCount >= 2) {
    auto &state = native->state;
    const float x0 = AMotionEvent_getX(event, 0) / native->density;
    const float y0 = AMotionEvent_getY(event, 0) / native->density;
    const float x1 = AMotionEvent_getX(event, 1) / native->density;
    const float y1 = AMotionEvent_getY(event, 1) / native->density;
    const float dx = x1 - x0, dy = y1 - y0;
    const float currentDistance = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
    state.camera.distance = std::clamp(
        state.pinchStartCameraDistance * state.pinchStartDistance / currentDistance,
        1.8f, 30.0f);
    const float midX = (x0 + x1) * 0.5f;
    const float midY = (y0 + y1) * 0.5f;
    const float viewportWidth = std::max(80.0f, width - 58.0f - inspector);
    const float viewportHeight = std::max(80.0f, height - 54.0f - timeline);
    const float focal = std::min(viewportWidth, viewportHeight) * 0.9f;
    state.camera.target = state.pinchStartCameraTarget;
    state.camera.pan(midX - state.pinchStartMidX,
                     midY - state.pinchStartMidY, focal);
    state.status = "CAMERA PAN / ZOOM";
    return 1;
  }

  if (action == AMOTION_EVENT_ACTION_POINTER_UP && native->state.pinching) {
    native->state.pinching = false;
    native->state.dragging = false;
    native->state.pointerInViewport = false;
    native->state.gestureObject = 0;
    return 1;
  }

  if (action == AMOTION_EVENT_ACTION_MOVE && native->state.dragging) {
    auto &state = native->state;
    const float dx = x - state.downX;
    const float dy = y - state.downY;
    if (std::abs(dx) + std::abs(dy) > 5.0f) state.pointerMoved = true;

    if (state.pointerInViewport && state.pointerMoved) {
      if (state.activeTool == 3) {
        state.camera.yaw = state.downCameraYaw + dx * 0.008f;
        state.camera.pitch = std::clamp(state.downCameraPitch + dy * 0.006f, -1.25f, 1.25f);
        state.status = "ORBIT CAMERA";
      }
      else if (state.gestureObject != 0 && state.activeTool >= 0 && state.activeTool <= 2) {
        state.updateGesturePreview(dx, dy);
      }
    }
    state.lastX = x;
    state.lastY = y;
    return 1;
  }

  if (action == AMOTION_EVENT_ACTION_UP) {
    auto &state = native->state;
    if (state.pinching) {
      state.pinching = false;
      state.dragging = false;
      state.pointerInViewport = false;
      return 1;
    }
    const float dx = x - state.downX;
    const float dy = y - state.downY;
    if (state.dragging && state.pointerInViewport && state.pointerMoved) {
      if (state.activeTool >= 0 && state.activeTool <= 2) {
        if (std::abs(dx) + std::abs(dy) > 5.0f) state.commitGesture();
        else state.cancelGesture();
      }
    }
    else if (!state.pointerMoved) {
      native->tap(x, y);
    }
    state.dragging = false;
    state.pointerInViewport = false;
    state.pointerMoved = false;
    state.gestureObject = 0;
    return 1;
  }

  if (action == AMOTION_EVENT_ACTION_CANCEL) {
    auto &state = native->state;
    if (state.gesturePreviewActive) state.cancelGesture();
    state.camera.yaw = state.downCameraYaw;
    state.camera.pitch = state.downCameraPitch;
    state.pinching = false;
    state.dragging = false;
    state.pointerInViewport = false;
    state.pointerMoved = false;
    return 1;
  }
  return 0;
}

}  // namespace autocraft_mobile

extern "C" void android_main(android_app *app)
{
  using namespace autocraft_mobile;
  app_dummy();
  NativeApp native;
  native.app = app;
  app->userData = &native;
  app->onAppCmd = onAppCommand;
  app->onInputEvent = onInputEvent;

  while (!app->destroyRequested) {
    android_poll_source *source = nullptr;
    int events = 0;
    const int timeout = native.surface == EGL_NO_SURFACE ? -1 : 0;
    const int result = ALooper_pollOnce(timeout, nullptr, &events,
                                        reinterpret_cast<void **>(&source));
    if (result >= 0 && source) source->process(app, source);
    if (app->destroyRequested) break;
    if (native.surface != EGL_NO_SURFACE) native.render();
  }

  native.ui.shutdown();
  native.destroySurface();
}
