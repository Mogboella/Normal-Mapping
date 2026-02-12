#include <glad/glad.h>

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "imgui_style.h"

#include <string>

#include "camera.h"
#include "model.h"
#include "shaders.h"

using namespace std;

int width = 1920, height = 1080;
bool showUI = true;
const char *project_name = "Lab 3 - Normal Mapping";

Camera camera(0.0f, 5.0f, 30.0f, 0.0f, 1.0f, 0.0f, -90.0f, -5.0f);

float deltaTime = 0.0f;
float lastFrame = 0.0f;
float rotationSpeed = 20.0f;

// -- skybox faces ---
const char *faces[6] = {
    "assets/skybox/px.png", // Right
    "assets/skybox/nx.png", // Left
    "assets/skybox/py.png", // Top
    "assets/skybox/ny.png", // Bottom
    "assets/skybox/pz.png", // Back (usually)
    "assets/skybox/nz.png"  // Front (usually)
};

// --- globals for input ---
Camera *gCamera = nullptr;
float gLastX = 0.0f;
float gLastY = 0.0f;
bool gFirstMouse = true;

bool enableNormalMapping = true;
bool enableCameraControl = false;

float normalMappingIntensity = 0.0f;
float roughness = 0.5f;
float metallic = 0.0f;
float ambientStrength = 0.2f;
glm::vec3 lightColor = glm::vec3(8.0f, 8.0f, 8.0f);
glm::vec3 lightPos = glm::vec3(10.0f, 12.0f, 10.0f);

struct SceneObject {
  std::string name;
  Model model;
  unsigned int normalMapTex = 0;
  unsigned int diffuseTex = 0;

  float rotateAngleDeg = 0.0f;

  glm::vec3 position = glm::vec3(0.0f);
  glm::vec3 rotationAxis = glm::vec3(0.0f, 1.0f, 0.0f);
  glm::vec3 scale = glm::vec3(1.0f);

  SceneObject(const std::string &n, const std::string &path)
      : name(n), model(path.c_str()) {}
};

void framebuffer_size_callback(GLFWwindow *window, int w, int h) {
  glViewport(0, 0, w, h);
}

void mouse_callback(GLFWwindow *window, double xpos, double ypos) {

  if (!enableCameraControl)
    return;

  if (!gCamera)
    return;

  if (gFirstMouse) {
    gLastX = (float)xpos;
    gLastY = (float)ypos;
    gFirstMouse = false;
  }

  float xoffset = (float)xpos - gLastX;
  float yoffset = gLastY - (float)ypos; // reversed: y ranges bottom->top
  gLastX = (float)xpos;
  gLastY = (float)ypos;

  gCamera->ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow *window, double xoffset, double yoffset) {
  if (!gCamera)
    return;
  gCamera->ProcessMouseScroll((float)yoffset);
}

void key_callback(GLFWwindow *window, int key, int scancode, int action,
                  int mods) {
  if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    glfwSetWindowShouldClose(window, true);

  if (key == GLFW_KEY_TAB && action == GLFW_PRESS) {
    enableCameraControl = !enableCameraControl;
    glfwSetInputMode(window, GLFW_CURSOR,
                     enableCameraControl ? GLFW_CURSOR_DISABLED
                                         : GLFW_CURSOR_NORMAL);
    gFirstMouse = true;
  }
}

void processInput(GLFWwindow *window) {

  if (!enableCameraControl)
    return;

  if (!gCamera)
    return;

  if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    gCamera->ProcessKeyboard(FRONT, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    gCamera->ProcessKeyboard(BACK, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    gCamera->ProcessKeyboard(LEFT, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    gCamera->ProcessKeyboard(RIGHT, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
    gCamera->ProcessKeyboard(UP, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
    gCamera->ProcessKeyboard(DOWN, deltaTime);
}

int main() {

  if (!glfwInit())
    return -1;

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

  GLFWwindow *window =
      glfwCreateWindow(width, height, project_name, nullptr, nullptr);

  if (!window) {
    cerr << "Failed to create window\n";
    glfwTerminate();
    return -1;
  }

  glfwMakeContextCurrent(window);
  glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
  glfwSetCursorPosCallback(window, mouse_callback);
  glfwSetScrollCallback(window, scroll_callback);
  glfwSetKeyCallback(window, key_callback);

  glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
    cerr << "Failed to initialize GLAD\n";
    return -1;
  }

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGui::StyleColorsDark();
  ApplyCustomStyle();

  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init("#version 330 core");

  gCamera = &camera;
  gLastX = width / 2.0f;
  gLastY = height / 2.0f;

  cout << "OpenGL Version: " << glGetString(GL_VERSION) << endl;

  // Configure OpenGL
  glEnable(GL_DEPTH_TEST);

  // Load shaders
  Shader shader("shaders/main.vert", "shaders/main.frag");
  Shader skyboxShader("shaders/skybox.vert", "shaders/skybox.frag");
  unsigned int cubemapTexture = skyboxShader.loadCubemap(faces);

  // Load Models
  vector<SceneObject> objects;
  objects.emplace_back("Cube", "assets/models/cube.obj");
  objects.back().normalMapTex = Model::loadTexture2D(
      "assets/models/cube/textures/Box002NormalsMap.tga.png");

  objects.emplace_back("Lemon", "assets/models/lemon.obj");
  objects.back().normalMapTex =
      Model::loadTexture2D("assets/models/lemon_2k/textures/"
                           "lemon_nor_gl_2k.jpg");
  objects.back().diffuseTex =
      Model::loadTexture2D("assets/models/lemon_2k/textures/lemon_diff_2k.jpg");

  objects.emplace_back("Rock", "assets/models/rock.obj");
  objects.back().normalMapTex = Model::loadTexture2D(
      "assets/models/rock/textures/sutr_zula_midle1_NormalsMap.jpeg");
  objects.back().diffuseTex = Model::loadTexture2D(
      "assets/models/rock/textures/sutr_zula_midle1_DiffuseMap.jpeg");

  objects.emplace_back("Bench", "assets/models/bench.obj");
  objects.back().normalMapTex =
      Model::loadTexture2D("assets/models/wooden_stool_02_2k/textures/"
                           "wooden_stool_02_nor_gl_2k.jpg");
  objects.back().diffuseTex = Model::loadTexture2D(
      "assets/models/wooden_stool_02_2k/textures/wooden_stool_02_diff_2k.jpg");

  const float spacing = 9.0f;

  // Side-by-side layout centered around origin
  float startX = -spacing * (objects.size() - 1) * 0.5f;
  for (int i = 0; i < (int)objects.size(); i++) {
    objects[i].position.x = startX + i * spacing;
    objects[i].position.z = 0.0f;
  }

  float skyboxVertices[] = {
      // positions
      -1.0f, 1.0f,  -1.0f, -1.0f, -1.0f, -1.0f, 1.0f,  -1.0f, -1.0f,
      1.0f,  -1.0f, -1.0f, 1.0f,  1.0f,  -1.0f, -1.0f, 1.0f,  -1.0f,

      -1.0f, -1.0f, 1.0f,  -1.0f, -1.0f, -1.0f, -1.0f, 1.0f,  -1.0f,
      -1.0f, 1.0f,  -1.0f, -1.0f, 1.0f,  1.0f,  -1.0f, -1.0f, 1.0f,

      1.0f,  -1.0f, -1.0f, 1.0f,  -1.0f, 1.0f,  1.0f,  1.0f,  1.0f,
      1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  -1.0f, 1.0f,  -1.0f, -1.0f,

      -1.0f, -1.0f, 1.0f,  -1.0f, 1.0f,  1.0f,  1.0f,  1.0f,  1.0f,
      1.0f,  1.0f,  1.0f,  1.0f,  -1.0f, 1.0f,  -1.0f, -1.0f, 1.0f,

      -1.0f, 1.0f,  -1.0f, 1.0f,  1.0f,  -1.0f, 1.0f,  1.0f,  1.0f,
      1.0f,  1.0f,  1.0f,  -1.0f, 1.0f,  1.0f,  -1.0f, 1.0f,  -1.0f,

      -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 1.0f,  1.0f,  -1.0f, -1.0f,
      1.0f,  -1.0f, -1.0f, -1.0f, -1.0f, 1.0f,  1.0f,  -1.0f, 1.0f};

  unsigned int skyboxVAO, skyboxVBO;
  glGenVertexArrays(1, &skyboxVAO);
  glGenBuffers(1, &skyboxVBO);
  glBindVertexArray(skyboxVAO);
  glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), skyboxVertices,
               GL_STATIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
  glBindVertexArray(0);

  // Render loop
  while (!glfwWindowShouldClose(window)) {
    float currentFrame = glfwGetTime();
    deltaTime = currentFrame - lastFrame;
    lastFrame = currentFrame;

    processInput(window);

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // Clear buffers
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // ImGui UI
    if (showUI) {
      ImGui::Begin("Material Controls");
      ImGui::Checkbox("Enable Normal Mapping", &enableNormalMapping);
      ImGui::SliderFloat("Normal Mapping Intensity", &normalMappingIntensity,
                         0.0f, 5.0f, "%.2f");
      ImGui::Separator();
      ImGui::Text("Use WASD + Space/Shift to move, mouse to look around.");
      ImGui::Text("Press TAB to toggle this UI.");
      ImGui::End();
    }

    // Set transformations
    glm::mat4 projection = glm::perspective(
        glm::radians(camera.zoom), (float)width / (float)height, 0.1f, 500.0f);
    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 skyboxView = glm::mat4(glm::mat3(view));

    // Use shader and set uniforms
    shader.use();
    shader.setMat4("projection", projection);
    shader.setMat4("view", view);
    shader.setVec3("cameraPos", camera.position);

    shader.setInt("useNormalMap", enableNormalMapping ? 1 : 0);

    shader.setFloat("normalMappingIntensity", normalMappingIntensity);
    shader.setVec3("lightColor", lightColor);
    shader.setVec3("lightPos", lightPos);
    shader.setFloat("roughness", roughness);
    shader.setFloat("metallic", metallic);
    shader.setFloat("ambientStrength", ambientStrength);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
    shader.setInt("skybox", 0);
    for (auto &o : objects) {

      glActiveTexture(GL_TEXTURE1);
      glBindTexture(GL_TEXTURE_2D, o.normalMapTex);
      shader.setInt("normalMap", 1);

      shader.setBool("hasDiffuseMap", o.diffuseTex != 0);

      glActiveTexture(GL_TEXTURE2);
      glBindTexture(GL_TEXTURE_2D, o.diffuseTex);
      shader.setInt("diffuseMap", 2);

      o.rotateAngleDeg += deltaTime * rotationSpeed;

      // model matrix
      glm::mat4 model = glm::mat4(1.0f);
      model = glm::translate(model, o.position);
      model =
          glm::rotate(model, glm::radians(o.rotateAngleDeg), o.rotationAxis);
      model = glm::scale(model, o.scale);
      shader.setMat4("model", model);

      o.model.Draw(shader);
    }

    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);

    skyboxShader.use();
    skyboxShader.setMat4("projection", projection);
    skyboxShader.setMat4("view", skyboxView);
    skyboxShader.setInt("skybox", 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);

    glBindVertexArray(skyboxVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);

    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);

    if (showUI) {
      ImGui::Render();
      ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }
    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  // Cleanup
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
  glfwTerminate();

  return 0;
}
