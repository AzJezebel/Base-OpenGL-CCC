#pragma once

namespace LowRenderer
{
	// Image we can draw into, then read as a texture
	class Framebuffer
	{
	public:
		explicit Framebuffer(bool hasDepth) : m_hasDepth(hasDepth) {}
		~Framebuffer();

		Framebuffer(const Framebuffer&) = delete;
		Framebuffer& operator=(const Framebuffer&) = delete;

		void Resize(int width, int height); // does nothing if the size is the same
		void Bind() const;                  // the next draws go into this image
		void BindTexture(unsigned int unit) const;
		void BindDepthTexture(unsigned int unit) const; // only with a depth

		int GetWidth() const { return m_width; }
		int GetHeight() const { return m_height; }

	private:
		void Destroy();

		bool m_hasDepth;
		unsigned int m_ID = 0;
		unsigned int m_colorTexture = 0;
		unsigned int m_depthTexture = 0;
		int m_width = 0;
		int m_height = 0;
	};
}
