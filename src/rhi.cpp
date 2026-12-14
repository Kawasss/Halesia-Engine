module Renderer.RHI;

import Renderer.CommandBuffer;
import Renderer.FramesInFlight;
import Renderer.VulkanGarbageManager;
import Renderer.Vulkan;

import std;

namespace rhi
{
	std::array<CommandBuffer, FIF::FRAME_COUNT> buffers;
	VkCommandPool commandPool;

	static CommandBuffer& GetCurrBuffer()
	{
		return buffers[FIF::frameIndex];
	}

	void InitBuffers()
	{
		commandPool = Vulkan::FetchNewCommandPool(Vulkan::GetContext().graphicsIndex);

		VkCommandBufferAllocateInfo allocInfo {
			.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
			.commandPool = commandPool,
			.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
			.commandBufferCount = static_cast<std::uint32_t>(buffers.size())
		};

		Vulkan::AllocateCommandBuffers(allocInfo, buffers);
	}

	void SwapBuffers()
	{
		FIF::frameIndex = (FIF::frameIndex + 1) % FIF::FRAME_COUNT;
	}

	void DestroyBuffers()
	{
		Vulkan::YieldCommandPool(Vulkan::GetContext().graphicsIndex, commandPool);
	}
}