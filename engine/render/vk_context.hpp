#pragma once
#include <vulkan/vulkan.h>
#include <array>
#include <string>
#include <vector>

struct SDL_Window;

namespace tw {

struct Color { float r, g, b, a = 1.0f; };

struct Texture {
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    VkDescriptorSet set = VK_NULL_HANDLE;
    int width = 0, height = 0;
};

// Source rectangle in texture pixels.
struct Region { float x, y, w, h; };

// Minimal 2D renderer: rounded rectangles with optional glow (lanterns!).
class VkContext {
public:
    VkContext(SDL_Window* window, const std::string& shaderDir);
    ~VkContext();
    VkContext(const VkContext&) = delete;
    VkContext& operator=(const VkContext&) = delete;

    bool beginFrame(Color clear);   // false if frame should be skipped (minimized/resizing)
    void rect(float x, float y, float w, float h, Color c, float radius = 0, float glow = 0);
    // Draw part of a texture. flipX mirrors horizontally.
    void sprite(const Texture* t, Region src, float x, float y, float w, float h,
                Color tint = {1, 1, 1, 1}, bool flipX = false);
    // Upload RGBA8 pixels; the context owns the texture.
    Texture* createTexture(const unsigned char* rgba, int w, int h);
    Texture* loadTexture(const std::string& path);   // PNG etc. via stb_image
    void endFrame();
    void onResize() { needsRecreate_ = true; }
    float width() const { return float(extent_.width); }
    float height() const { return float(extent_.height); }

private:
    static constexpr int kFrames = 2;
    struct Frame {
        VkCommandBuffer cmd = VK_NULL_HANDLE;
        VkSemaphore imageAvailable = VK_NULL_HANDLE;
        VkFence inFlight = VK_NULL_HANDLE;
    };

    void createInstance();
    void pickDevice();
    void createSwapchain();
    void destroySwapchain();
    void createPipeline(const std::string& shaderDir);
    void createDescriptors();
    uint32_t findMemory(uint32_t typeBits, VkMemoryPropertyFlags props);
    void bindTexture(const Texture* t);
    void transition(VkCommandBuffer cmd, VkImage img, VkImageLayout from, VkImageLayout to);

    SDL_Window* window_;
    VkInstance instance_ = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT messenger_ = VK_NULL_HANDLE;
    VkSurfaceKHR surface_ = VK_NULL_HANDLE;
    VkPhysicalDevice gpu_ = VK_NULL_HANDLE;
    VkDevice device_ = VK_NULL_HANDLE;
    uint32_t queueFamily_ = 0;
    VkQueue queue_ = VK_NULL_HANDLE;
    VkCommandPool pool_ = VK_NULL_HANDLE;

    VkSwapchainKHR swapchain_ = VK_NULL_HANDLE;
    VkFormat format_ = VK_FORMAT_B8G8R8A8_UNORM;
    VkExtent2D extent_{};
    std::vector<VkImage> images_;
    std::vector<VkImageView> views_;
    std::vector<VkSemaphore> renderDone_;   // one per swapchain image
    bool needsRecreate_ = false;

    VkPipelineLayout layout_ = VK_NULL_HANDLE;
    VkDescriptorSetLayout setLayout_ = VK_NULL_HANDLE;
    VkDescriptorPool descPool_ = VK_NULL_HANDLE;
    VkSampler sampler_ = VK_NULL_HANDLE;
    std::vector<Texture*> textures_;
    Texture* white_ = nullptr;
    const Texture* bound_ = nullptr;
    VkPipeline pipeline_ = VK_NULL_HANDLE;

    std::array<Frame, kFrames> frames_{};
    uint32_t frameIndex_ = 0, imageIndex_ = 0;
    bool frameActive_ = false;
};

}  // namespace tw
