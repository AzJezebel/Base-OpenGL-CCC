#include "Core/Debug/GLDebug.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <iostream>

namespace Core::Debug
{
	static const char* TypeToString(GLenum type)
	{
		switch (type)
		{
		case GL_DEBUG_TYPE_ERROR:               return "ERROR";
		case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: return "DEPRECATED";
		case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:  return "UNDEFINED BEHAVIOR";
		case GL_DEBUG_TYPE_PORTABILITY:         return "PORTABILITY";
		case GL_DEBUG_TYPE_PERFORMANCE:         return "PERFORMANCE";
		default:                                return "OTHER";
		}
	}

	static void APIENTRY OnGLMessage(GLenum /*source*/, GLenum type, GLuint id, GLenum /*severity*/,
		GLsizei /*length*/, const GLchar* message, const void* /*userParam*/)
	{
		std::cerr << "[OpenGL] " << TypeToString(type) << " (" << id << ") : " << message << std::endl;
	}

	void EnableGLDebugOutput()
	{
		// Part of OpenGL 4.3, so GLAD does not load it for a 4.1 window. Most cards still have it, but not a Mac.
		if (glDebugMessageCallback == nullptr && glfwExtensionSupported("GL_KHR_debug"))
		{
			glad_glDebugMessageCallback = reinterpret_cast<PFNGLDEBUGMESSAGECALLBACKPROC>(glfwGetProcAddress("glDebugMessageCallback"));
			glad_glDebugMessageControl = reinterpret_cast<PFNGLDEBUGMESSAGECONTROLPROC>(glfwGetProcAddress("glDebugMessageControl"));
		}
		if (glDebugMessageCallback == nullptr || glDebugMessageControl == nullptr)
			return;

		glEnable(GL_DEBUG_OUTPUT);
		glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS); // a breakpoint in OnGLMessage shows the faulty call in the stack
		glDebugMessageCallback(OnGLMessage, nullptr);

		// Notifications are only driver chatter
		glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);
	}
}
