#include "LowRenderer/Framebuffer.h"

#include "LowRenderer/Gpu.h"

namespace LowRenderer
{
	Framebuffer::~Framebuffer()
	{
		Destroy();
	}

	void Framebuffer::Destroy()
	{
		Gpu::DeleteFramebuffer(m_ID);
		Gpu::DeleteTexture(m_colorTexture);
		Gpu::DeleteTexture(m_depthTexture);
		m_ID = 0;
		m_colorTexture = 0;
		m_depthTexture = 0;
	}

	void Framebuffer::Resize(int width, int height)
	{
		if (width == m_width && height == m_height)
			return;

		Destroy();
		m_width = width;
		m_height = height;

		m_colorTexture = Gpu::CreateTexture(Gpu::TextureFormat::HDR, width, height, nullptr, false);
		if (m_hasDepth)
			m_depthTexture = Gpu::CreateTexture(Gpu::TextureFormat::DEPTH, width, height, nullptr, false);
		m_ID = Gpu::CreateFramebuffer(m_colorTexture, m_depthTexture);
	}

	void Framebuffer::Bind() const
	{
		Gpu::BindFramebuffer(m_ID, m_width, m_height);
	}

	void Framebuffer::BindTexture(unsigned int unit) const
	{
		Gpu::BindTexture(unit, m_colorTexture);
	}

	void Framebuffer::BindDepthTexture(unsigned int unit) const
	{
		Gpu::BindTexture(unit, m_depthTexture);
	}
}
