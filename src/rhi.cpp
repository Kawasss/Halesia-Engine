module Renderer.RHI;

import Renderer.CommandBuffer;
import Renderer.FramesInFlight;
import Renderer.VulkanGarbageManager;
import Renderer.Buffer;
import Renderer.Vulkan;

import std;

namespace rhi
{
	std::array<CommandBuffer, FIF::FRAME_COUNT> buffers;
	VkCommandPool commandPool;

	std::uint32_t prevIndex;

	static CommandBuffer& GetCurrBuffer()
	{
		return buffers[FIF::frameIndex];
	}

	void InitBuffers()
	{
		prevIndex = FIF::FRAME_COUNT - 1;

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
		prevIndex = FIF::frameIndex;
		FIF::frameIndex = (FIF::frameIndex + 1) % FIF::FRAME_COUNT;
	}

	void DestroyBuffers()
	{
		Vulkan::YieldCommandPool(Vulkan::GetContext().graphicsIndex, commandPool);
	}

	void RestartBuffer()
	{
		GetActiveCommandBuffer().Reset();
		GetActiveCommandBuffer().Begin();
	}

	void CopyBuffer(const Buffer& src, const Buffer& dst, const std::span<const VkBufferCopy>& regions)
	{
		GetActiveCommandBuffer().CopyBuffer(src.Get(), dst.Get(), static_cast<std::uint32_t>(regions.size()), regions.data());
	}

	void CopyBuffer(const Buffer& src, const Buffer& dst, const VkBufferCopy& region)
	{
		GetActiveCommandBuffer().CopyBuffer(src.Get(), dst.Get(), 1, &region);
	}

	void CopyImage(const Image& src, VkImageLayout srcImageLayout, const Image& dst, VkImageLayout dstImageLayout, const std::span<const VkImageCopy>& regions)
	{
		GetActiveCommandBuffer().CopyImage(src.image.Get(), srcImageLayout, dst.image.Get(), dstImageLayout, static_cast<std::uint32_t>(regions.size()), regions.data());
	}

	void CopyImage(const Image& src, VkImageLayout srcImageLayout, const Image& dst, VkImageLayout dstImageLayout, const VkImageCopy& region)
	{
		GetActiveCommandBuffer().CopyImage(src.image.Get(), srcImageLayout, dst.image.Get(), dstImageLayout, 1, &region);
	}

	void CopyBufferToImage(const Buffer& src, const Image& dst, VkImageLayout dstImageLayout, const std::span<const VkBufferImageCopy>& regions)
	{
		GetActiveCommandBuffer().CopyBufferToImage(src.Get(), dst.image.Get(), dstImageLayout, static_cast<std::uint32_t>(regions.size()), regions.data());
	}

	void CopyBufferToImage(const Buffer& src, const Image& dst, VkImageLayout dstImageLayout, const VkBufferImageCopy& region)
	{
		GetActiveCommandBuffer().CopyBufferToImage(src.Get(), dst.image.Get(), dstImageLayout, 1, &region);
	}

	const CommandBuffer& GetActiveCommandBuffer()
	{
		return buffers[FIF::frameIndex];
	}
}