#include <iostream>
#include <fstream>
#include <cmath>
#include <vector>
#include <CL/cl.h>

struct s_Color {
    unsigned char r, g, b;
};

int main () {
cl_uint numPlatforms;
clGetPlatformIDs(0, nullptr, &numPlatforms);
std::vector<cl_platform_id> platforms(numPlatforms);
clGetPlatformIDs(numPlatforms, platforms.data(), nullptr);

for (auto plat : platforms) {
    cl_uint numDevices;
    clGetDeviceIDs(plat, CL_DEVICE_TYPE_ALL, 0, nullptr, &numDevices);
    std::vector<cl_device_id> devices(numDevices);
    clGetDeviceIDs(plat, CL_DEVICE_TYPE_ALL, numDevices, devices.data(), nullptr);

    for (auto dev : devices) {
        char name[128];
        clGetDeviceInfo(dev, CL_DEVICE_NAME, sizeof(name), name, nullptr);
        std::cout << "Device found: " << name << std::endl;
    }
}

}