#include "core/core.h"

#include <filesystem>
#include <memory>

#include <GLFW/glfw3.h>
#include <vulkan/vulkan_core.h>

#include "RHI/Device.h"
#include "RHI/VulkanRHI.h"
#include "Renderer/Renderer.h"
#include "core/Log.h"
#include "core/Macros.h"
#include "core/PlatformCore.h"
#include "core/ShaderCompiler.h"
#include "core/TypesDefs.h"
#include "core/VFS.h"
#include "core/Window.h"

void SM::Engine::run(int argc, char* argv[]) {
    SM_LOG_INFO("CORE", "Engine running...");
    namespace fs = std::filesystem;

    auto exeDir = SM::getExecutablePath().parent_path();
    // Looking for absolute program direcory path
    if (!fs::is_directory(exeDir) || fs::is_empty(exeDir)) {
        SM_LOG_WARN("CORE", "Wrong/Empty executable directory path: {}", exeDir.string());
    }
    SM_LOG_INFO("CORE", "Absolute program directory path: {}", exeDir.string());

    init(exeDir);

    mainLoop();
    cleanup();
}

void SM::Engine::init(std::filesystem::path exeDir) {
    SM_LOG_INFO("CORE", "Engine initialization...");

    // Window/Platform init
    // TODO: Different surface by different WindowType
    // TODO: Framebuffer resizing
    win = SM::Window::getInstance();
    win->init(800, 600, "SCHNITZEL");

    // RHI building
    // Render Hardware Interface - (instance, device, surface, queues);
    rhi = std::make_shared<SM::VulkanRHI>(VK_API_VERSION_1_3,
                                          SM::WindowHandle{
                                              SM::WindowType::GLFW,
                                              win->getGlfwWindow() });

    // The resources directory which is located in the project’s root directory,
    // what simplifies runtime working on dev stage 
#ifdef SM_BUILD_DEBUG_MODE
    auto resDir = std::filesystem::path(SM_SOURCE_DIRECTORY) / "resources"; // resources dir used in dev stage 
#elif defined (SM_BUILD_RELEASE_MODE)
    auto resDir = exeDir / "resources"; // resources dir exectly near of exe 
#endif
        
    vfs = std::make_shared<SM::VFS>();
    vfs->mount("shaders", resDir / "shaders");
    
    compiler = std::make_unique<SM::ShaderCompiler>();
    compiler->SetOptimizationLevel(shaderc_optimization_level_performance);
#ifdef SM_BUILD_DEBUG_MODE
    compiler->SetGenerateDebugInfo(true);
    compiler->SetOptimizationLevel(shaderc_optimization_level_zero); // easier to debug in RenderDoc
#endif

    auto vertShader = compiler->CompileFromFile(vfs->resolve("shaders/shader.vert").value(), SM::ShaderStage::Vertex);
    SM_LOG_DEBUG("CORE", "Vertex shader compiled successfully:{}{}", vertShader.success, vertShader.errorMessage.empty() ? "" : ", message: " + vertShader.errorMessage);

    auto fragShader = compiler->CompileFromFile(vfs->resolve("shaders/shader.frag").value(), SM::ShaderStage::Fragment);
    SM_LOG_DEBUG("CORE", "Fragment shader compiled successfully:{}{}", fragShader.success, fragShader.errorMessage.empty() ? "" : ", message: " + fragShader.errorMessage);

    renderer = std::make_unique<SM::Renderer>(rhi, vertShader, fragShader);
}

void SM::Engine::mainLoop() {
    SM_LOG_INFO("CORE", "Engine starting...");
    while (!win->shouldClose()) {
        win->pollEvents();

        renderer->beginFrame();
        
        renderer->drawExample();
        
        renderer->endFrame();
    };
}

void SM::Engine::cleanup() {
    SM_LOG_INFO("CORE", "Engine destroying...");
    rhi->device()->waitIdle();

    renderer->destroy();
    rhi->destroy();
    win->destroy();
}
