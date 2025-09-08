// blackhole.cpp
// A simple raytracer that simulates gravitational lensing by a black hole
// Uses OpenGL compute shaders for raytracing and rendering

#include <iostream>
#include <vector>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <CL/cl.h>
#include "common.hpp"
#include "engine.hpp"
#include <filesystem>

using namespace glm;
using namespace std;
using Clock = std::chrono::high_resolution_clock;

BlackHole SagA(vec3(0.0f, 0.0f, 0.0f), 8.54e36); 

vector<ObjectData> objects = {
    { vec4(4e11f, 0.0f, 0.0f, 4e10f)   , vec4(1,1,0,1), 1.98892e30 },
    { vec4(0.0f, 0.0f, 4e11f, 4e10f)   , vec4(1,0,0,1), 1.98892e30 },
    { vec4(0.0f, 0.0f, 0.0f, SagA.r_s) , vec4(0,0,0,1), static_cast<float>(SagA.mass)  },
    //{ vec4(6e10f, 0.0f, 0.0f, 5e10f), vec4(0,1,0,1) }
};
Camera camera;

c_Engine engine(&objects, &SagA);
std::vector<unsigned char> framePixels(engine.WIDTH * engine.HEIGHT * 3);
void setupCameraCallbacks(GLFWwindow* window) {
    glfwSetWindowUserPointer(window, &camera);

    glfwSetMouseButtonCallback(window, [](GLFWwindow* win, int button, int action, int mods) {
        Camera* cam = (Camera*)glfwGetWindowUserPointer(win);
        cam->processMouseButton(button, action, mods, win);
    });

    glfwSetCursorPosCallback(window, [](GLFWwindow* win, double x, double y) {
        Camera* cam = (Camera*)glfwGetWindowUserPointer(win);
        cam->processMouseMove(x, y);
    });

    glfwSetScrollCallback(window, [](GLFWwindow* win, double xoffset, double yoffset) {
        Camera* cam = (Camera*)glfwGetWindowUserPointer(win);
        cam->processScroll(xoffset, yoffset);
    });

    glfwSetKeyCallback(window, [](GLFWwindow* win, int key, int scancode, int action, int mods) {
        Camera* cam = (Camera*)glfwGetWindowUserPointer(win);
        cam->processKey(key, scancode, action, mods);
    });
}


void simulateCameraMovement(const double now, Camera& cam, GLFWwindow* win) {
    // std::cout << "camera radius: " << cam.radius << "x:" << cam.position().x << " y:" << cam.position().y << " z:" << cam.position().z << std::endl;
    double targetElevation = 1.43f;
    double error = 1e-3;
    std::cout << "camera radius:" << cam.radius << "azimuth:" << cam.azimuth << " elevation:" << cam.elevation << std::endl;
    if (cam.radius < 1.2e11f) {
        cam.processScroll(0, -0.25f); // zoom out
        return;
    }

    if (abs(cam.elevation - targetElevation) > error) {
        std::cout << "Adjusting elevation..." << std::endl;
        if (cam.elevation < targetElevation)
            cam.elevation += 0.01f;
        else
            cam.elevation -= 0.01f;
    } else {
        if (cam.azimuth <= 2 * M_PI){
            std::cout << "Adjusting azimuth..." << std::endl;
            cam.azimuth += 0.1f;
        }
        else {
            cam.elevation += abs(cam.elevation - M_PI/2) * 0.1f; 
            if (cam.elevation > M_PI) cam.elevation = M_PI;
        }
    }



}

// -- MAIN -- //
int main() {
    std::ofstream outputFile("C:\\Users\\madan\\Desktop\\segFault-cd\\Shenanigans\\gargantua\\test.txt");
    std::string ffmpegCmd = 
    R"(C:\Users\madan\Downloads\ffmpeg-master-latest-win64-gpl-shared.zip\ffmpeg-master-latest-win64-gpl-shared\bin\ffmpeg.exe -y -f rawvideo -pixel_format rgb24 -video_size 800x600 -framerate 60 -i - -c:v libx264 -pix_fmt yuv420p blackhole.mp4)";
    FILE* pipe = _popen(ffmpegCmd.c_str(), "wb");  // 'wb' for Windows binary
    if (!pipe) {
        std::cerr << "Failed to open ffmpeg pipe!" << std::endl;
        return -1;
    }
    std::filesystem::path file = "blackhole.mp4";
    std::cout << "Full path: " << std::filesystem::absolute(file) << std::endl;

    cl_platform_id platform;
    cl_device_id device;
    cl_uint numPlatforms;

    // Get the first available platform
    clGetPlatformIDs(1, &platform, &numPlatforms);

    // Get the first device from that platform
    clGetDeviceIDs(platform, CL_DEVICE_TYPE_ALL, 1, &device, NULL);

    // ---- FIX: declare these variables ----
    char buffer[1024];          // to hold the device name
    cl_device_type type;        // to hold the device type
    // --------------------------------------

    // Query and print device name
    clGetDeviceInfo(device, CL_DEVICE_NAME, sizeof(buffer), buffer, NULL);
    std::cout << "Using device: " << buffer << std::endl;

    // Query and print device type
    clGetDeviceInfo(device, CL_DEVICE_TYPE, sizeof(type), &type, NULL);
    if (type & CL_DEVICE_TYPE_GPU) std::cout << "Device type: GPU" << std::endl;
    if (type & CL_DEVICE_TYPE_CPU) std::cout << "Device type: CPU" << std::endl;

    setupCameraCallbacks(engine.window);
    // vector<unsigned char> pixels(engine.WIDTH * engine.HEIGHT * 3);

    auto t0 = Clock::now();
    lastPrintTime = chrono::duration<double>(t0.time_since_epoch()).count();

    double lastTime = glfwGetTime();
    int   renderW  = 800, renderH = 600, numSteps = 80000;
    while (!glfwWindowShouldClose(engine.window)) {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);  // optional, but good practice
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        double now   = glfwGetTime();
        double dt    = now - lastTime;   // seconds since last frame
        lastTime     = now;

        // simulate camera movement
        simulateCameraMovement(now, camera, engine.window);

        // Gravity
        for (auto& obj : objects) {
            for (auto& obj2 : objects) {
                if (&obj == &obj2) continue; // skip self-interaction
                 float dx  = obj2.posRadius.x - obj.posRadius.x;
                 float dy = obj2.posRadius.y - obj.posRadius.y;
                 float dz = obj2.posRadius.z - obj.posRadius.z;
                 float distance = sqrt(dx * dx + dy * dy + dz * dz);
                 if (distance > 0) {
                        vector<double> direction = {dx / distance, dy / distance, dz / distance};
                        //distance *= 1000;
                        double Gforce = (G * obj.mass * obj2.mass) / (distance * distance);

                        double acc1 = Gforce / obj.mass;
                        std::vector<double> acc = {direction[0] * acc1, direction[1] * acc1, direction[2] * acc1};
                        if (Gravity) {
                            obj.velocity.x += acc[0];
                            obj.velocity.y += acc[1];
                            obj.velocity.z += acc[2];

                            obj.posRadius.x += obj.velocity.x;
                            obj.posRadius.y += obj.velocity.y;
                            obj.posRadius.z += obj.velocity.z;
                            cout << "velocity: " <<obj.velocity.x<<", " <<obj.velocity.y<<", " <<obj.velocity.z<<endl;
                        }
                    }
            }
        }



        // ---------- GRID ------------- //
        // 2) rebuild grid mesh on CPU
        engine.generateGrid(objects);
        // 5) overlay the bent grid
        mat4 view = lookAt(camera.position(), camera.target, vec3(0,1,0));
        mat4 proj = perspective(radians(60.0f), float(engine.COMPUTE_WIDTH)/engine.COMPUTE_HEIGHT, 1e9f, 1e14f);
        mat4 viewProj = proj * view;
        engine.drawGrid(viewProj);

        // ---------- RUN RAYTRACER ------------- //
        glViewport(0, 0, engine.WIDTH, engine.HEIGHT);
        engine.dispatchCompute(camera);
        engine.drawFullScreenQuad();

        // 6) present to screen
        glfwSwapBuffers(engine.window);
        glfwPollEvents();

        // read pixels and write to FFmpeg
        glReadPixels(0, 0, engine.WIDTH, engine.HEIGHT, GL_RGB, GL_UNSIGNED_BYTE, framePixels.data());
        // std::cout << framePixels.size() << " data: " << (int)framePixels[framePixels.size()/2] << " zeros: " << std::count(framePixels.begin(), framePixels.end(), 0) << std::endl;
        fwrite(framePixels.data(), 1, framePixels.size(), pipe);
        fflush(pipe);
        
        if (outputFile.is_open()) {
            for (size_t i = 0; i < framePixels.size(); ++i) {
                outputFile << static_cast<int>(framePixels[i]) << " ";
            }
        } else {
            // Error opening file
            std::cerr << "Error opening file!" << std::endl;
            return 1; // Indicate an error
        }
        outputFile << std::endl; // New line after each frame


        if (camera.azimuth >= 6.0f) {
            _pclose(pipe);
            glfwSetWindowShouldClose(engine.window, true);
        }
    }
    outputFile.close();

    glfwDestroyWindow(engine.window);
    glfwTerminate();
    return 0;
}

