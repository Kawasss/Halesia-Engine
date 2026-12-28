export module Renderer.RHI;

import std;

import Renderer.Buffer;
import Renderer.Texture;
import Renderer.CommandBuffer;

import <vulkan/vulkan.h>;

export namespace rhi
{
	void InitBuffers();
	void SwapBuffers();
	void DestroyBuffers();

	void RestartBuffer();

	/// <summary>
	/// returns the command buffer used in the current frame, this buffer is no longer active when SwapBuffers() is called
	/// </summary>
	/// <returns></returns>
	const CommandBuffer& GetActiveCommandBuffer();

	void CopyBuffer(const Buffer& src, const Buffer& dst, const std::span<const VkBufferCopy>& regions);
	void CopyBuffer(const Buffer& src, const Buffer& dst, const VkBufferCopy& region);

	void CopyImage(const Image& src, VkImageLayout srcImageLayout, const Image& dst, VkImageLayout dstImageLayout, const std::span<const VkImageCopy>& regions);
	void CopyImage(const Image& src, VkImageLayout srcImageLayout, const Image& dst, VkImageLayout dstImageLayout, const VkImageCopy& region);

	void CopyBufferToImage(const Buffer& src, const Image& dst, VkImageLayout dstImageLayout, const std::span<const VkBufferImageCopy>& regions);
	void CopyBufferToImage(const Buffer& src, const Image& dst, VkImageLayout dstImageLayout, const VkBufferImageCopy& region);
}