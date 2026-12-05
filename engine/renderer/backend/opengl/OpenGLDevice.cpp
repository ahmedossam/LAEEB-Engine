#include "OpenGLBuffer.h"
#include "OpenGLTexture.h"
#include "OpenGLDevice.h"
#include "OpenGLShader.h"
#include "OpenGLPipeline.h"
#include "OpenGLCommandList.h"
#include "engine/core/Log.h"
#include <GLFW/glfw3.h>

namespace LAEEB {

    bool OpenGLDevice::s_GladInitialized = false;

    std::shared_ptr<RHIDevice> RHIDevice::Create(GraphicsBackend backend) {
        switch (backend) {
            case GraphicsBackend::OpenGL:
                return std::make_shared<OpenGLDevice>();
            default:
                LAEEB_LOG_WARN("Backend not fully initialized, defaulting to OpenGL.");
                return std::make_shared<OpenGLDevice>();
        }
    }

    OpenGLDevice::OpenGLDevice() {
        if (!s_GladInitialized) {
            int status = gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);
            if (!status) {
                LAEEB_LOG_ERROR("Failed to initialize GLAD / OpenGL Context!");
            } else {
                LAEEB_LOG_INFO("OpenGL RenderDevice Initialized successfully.");
                LAEEB_LOG_INFO("Vendor: ", (const char*)glGetString(GL_VENDOR));
                LAEEB_LOG_INFO("Renderer: ", (const char*)glGetString(GL_RENDERER));
                LAEEB_LOG_INFO("Version: ", (const char*)glGetString(GL_VERSION));
                s_GladInitialized = true;
            }
        }
    }

    OpenGLDevice::~OpenGLDevice() {
        LAEEB_LOG_INFO("OpenGL RenderDevice Shutdown.");
    }

    RHIBufferRef OpenGLDevice::CreateBuffer(const BufferDesc& desc) {
        return std::make_shared<OpenGLBuffer>(desc);
    }

    RHITextureRef OpenGLDevice::CreateTexture(const TextureDesc& desc) {
        return std::make_shared<OpenGLTexture>(desc);
    }

    RHIShaderRef OpenGLDevice::CreateShader(const ShaderDesc& desc) {
        return std::make_shared<OpenGLShader>(desc);
    }

    RHIPipelineRef OpenGLDevice::CreateGraphicsPipeline(const GraphicsPipelineDesc& desc, RHIShaderRef vertexShader, RHIShaderRef pixelShader) {
        return std::make_shared<OpenGLPipeline>(desc, vertexShader, pixelShader);
    }

    RHICommandListRef OpenGLDevice::CreateCommandList() {
        return std::make_shared<OpenGLCommandList>();
    }

    void OpenGLDevice::SubmitCommandList(RHICommandListRef cmdList) {
        // In OpenGL, commands in cmdList execute directly or via display list / flush
        glFlush();
    }

    void OpenGLDevice::WaitIdle() {
        glFinish();
    }

} // namespace LAEEB
