/*
 * Copyright (c) 2010, Tae-young Jung
 * All rights reserved.
 * 
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *    This product includes software developed by the <organization>.
 * 4. Neither the name of the <organization> nor the
 *    names of its contributors may be used to endorse or promote products
 *    derived from this software without specific prior written permission.
 * 
 * THIS SOFTWARE IS PROVIDED BY <COPYRIGHT HOLDER> ''AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL <COPYRIGHT HOLDER> BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

// OpenGLView.cpp : implementation file
//

#include "stdafx.h"
#include "yuvplayer.h"
#include "OpenGLView.h"

#include <gl/gl.h>

// COpenGLView

IMPLEMENT_DYNCREATE(COpenGLView, CView)

COpenGLView::COpenGLView()
{
	loaded[0] = FALSE;
	loaded[1] = FALSE;

	t_width = 0;
	t_height = 0;

	ratio = 1.0;

	im = NULL;
	im_pixels = 0;

	// Mouse tracking
	m_trackingMouse = FALSE;
	m_savedTitle[0] = L'\0';
	m_warnedTexLimit = FALSE;

	m_verticalFlip = FALSE;
	m_imageHeight = 0;
}

COpenGLView::~COpenGLView()
{
}

BEGIN_MESSAGE_MAP(COpenGLView, CView)
	ON_WM_CREATE()
	ON_WM_SIZE()
	ON_WM_DESTROY()
	ON_WM_ERASEBKGND()
	ON_WM_MOUSEMOVE()
	ON_WM_SETCURSOR()
END_MESSAGE_MAP()


// COpenGLView drawing

void COpenGLView::OnDraw(CDC* pDC)
{
	CDocument* pDoc = GetDocument();
	HDC dc = ::GetDC(m_hWnd);

	int i;

	// TODO: add draw code here	
	glClear(GL_COLOR_BUFFER_BIT);		// clear screen and depth buffer

	// Flip the visible rows only, not the padded texture.
	int qh = t_height;
	float v0 = 0.f, v1 = 1.f;
	if (t_height > 0 && m_imageHeight > 0) {
		qh = m_imageHeight;
		v1 = (float)m_imageHeight / t_height;
		if (m_verticalFlip) {
			v0 = v1;
			v1 = 0.f;
		}
	}

	for (i = 0 ; i < 2 ; i++)
	{
		if( loaded[i] ){
			glBindTexture( GL_TEXTURE_2D, texture[i]);
			glBegin(GL_QUADS);
				glTexCoord2f( 0.f, v0 );
				glVertex3i( 0, 0, i);

				glTexCoord2f( 0.f, v1 );
				glVertex3i( 0, qh, i);

				glTexCoord2f( 1.f, v1 );
				glVertex3i( t_width, qh, i);

				glTexCoord2f( 1.f, v0 );
				glVertex3i( t_width, 0, i);
			glEnd();
		}
	}

	SwapBuffers( dc );
	::ReleaseDC( m_hWnd, dc );

}


// COpenGLView diagnostics

#ifdef _DEBUG
void COpenGLView::AssertValid() const
{
	CView::AssertValid();
}

#ifndef _WIN32_WCE
void COpenGLView::Dump(CDumpContext& dc) const
{
	CView::Dump(dc);
}
#endif
#endif //_DEBUG


// COpenGLView message handlers
BOOL COpenGLView::PreCreateWindow(CREATESTRUCT& cs)

{

       // TODO: Modify the Window class or styles here by modifying
       cs.style |= WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CS_OWNDC; 

       return CView::PreCreateWindow(cs);

} 
int COpenGLView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CView::OnCreate(lpCreateStruct) == -1)
		return -1;

	// TODO:  Add your specialized creation code here
	int nPixelFormat;					// our pixel format index

	static PIXELFORMATDESCRIPTOR pfd = {
		sizeof(PIXELFORMATDESCRIPTOR),	// size of structure
		1,								// default version
		PFD_DRAW_TO_WINDOW |			// window drawing support
		PFD_SUPPORT_OPENGL |			// OpenGL support
		PFD_DOUBLEBUFFER,				// double buffering support
		PFD_TYPE_RGBA,					// RGBA color mode
		32,								// 32 bit color mode
		0, 0, 0, 0, 0, 0,				// ignore color bits, non-palettized mode
		0,								// no alpha buffer
		0,								// ignore shift bit
		0,								// no accumulation buffer
		0, 0, 0, 0,						// ignore accumulation bits
		0,								// no z-buffer size
		0,								// no stencil buffer
		0,								// no auxiliary buffer
		PFD_MAIN_PLANE,					// main drawing plane
		0,								// reserved
		0, 0, 0 };						// layer masks ignored

	HDC hdc = ::GetDC(m_hWnd);

	nPixelFormat = ChoosePixelFormat(hdc, &pfd);
	BOOL success = SetPixelFormat(hdc, nPixelFormat, &pfd);
	m_hRC = wglCreateContext(hdc);

	wglMakeCurrent(hdc, m_hRC);

	glDisable(GL_DEPTH_TEST);
	glEnable(GL_TEXTURE_2D);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); 

	glGenTextures( 2, texture );
	glBindTexture(GL_TEXTURE_2D, texture[0] );
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); 

	glBindTexture(GL_TEXTURE_2D, texture[1] );
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); 

	glClearColor(0,0,0,0);

	return 0;
}

void COpenGLView::OnSize(UINT nType, int cx, int cy)
{
	CView::OnSize(nType, cx, cy);

	// TODO: Add your message handler code here
	if (cx <= 0 || cy <= 0)
		return;   // minimized: glOrtho would divide by zero

	glViewport( 0, 0, cx, cy );
	
    glMatrixMode(GL_PROJECTION);	// set projection matrix current matrix
	glLoadIdentity();
	glOrtho( 0, cx, cy, 0, 0, 100);

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	glTranslatef( 0, 0, -10.0f );
	glScalef( ratio, ratio, 1.f );

}

void COpenGLView::OnDestroy()
{
	CView::OnDestroy();

	// TODO: Add your message handler code here
	wglDeleteContext(m_hRC);
}

void COpenGLView::SetParam(int width, int height, float ratio)
{
	for( t_width = 2  ; t_width  < width  ; t_width  *= 2 );
	for( t_height = 2 ; t_height < height ; t_height *= 2 );

	this->ratio = ratio;
	m_imageHeight = height;
	
	loaded[0] = FALSE;
	loaded[1] = FALSE;
}

void COpenGLView::SetFlip(BOOL flip)
{
	m_verticalFlip = flip;
}

void COpenGLView::LoadTexture(unsigned char* rgba)
{
	// Store pointer for mouse-over pixel reading
	im = rgba;
	im_pixels = (rgba != NULL) ? (__int64)t_width * t_height : 0;

	// Check GPU maximum texture size to avoid driver-level failures
	// (e.g. 16384-wide images on GPUs limited to 8192)
	GLint maxTexSize = 0;
	glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTexSize);
	if (maxTexSize > 0 && (t_width > maxTexSize || t_height > maxTexSize)) {
		if (!m_warnedTexLimit) {
			m_warnedTexLimit = TRUE;
			wchar_t msg[256];
			wsprintf(msg, L"Image texture (%d x %d) exceeds the GPU maximum texture size (%d x %d).\n\n"
				L"Please reduce the image size (Size -> Custom).",
				t_width, t_height, (int)maxTexSize, (int)maxTexSize);
			AfxMessageBox(msg, MB_OK | MB_ICONERROR);
		}
		return;
	}
	m_warnedTexLimit = FALSE;

	glBindTexture(GL_TEXTURE_2D, texture[0] );
	if( loaded[0] )
		glTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, t_width, t_height, GL_RGBA, GL_UNSIGNED_BYTE, rgba );
	else {
		glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, t_width, t_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba );
		loaded[0] = TRUE;
	}
	Invalidate(NULL);
}

void COpenGLView::InvalidateImage()
{
	im = NULL;
	im_pixels = 0;
}

void COpenGLView::LoadSegmentTexture(unsigned char* segment)
{
	GLint maxTexSize = 0;
	glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTexSize);
	if (maxTexSize > 0 && (t_width > maxTexSize || t_height > maxTexSize))
		return;
	glBindTexture(GL_TEXTURE_2D, texture[1] );
	if( loaded[1] )
		glTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, t_width, t_height, GL_RGBA, GL_UNSIGNED_BYTE, segment );
	else{
		glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, t_width, t_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, segment );
		loaded[1] = TRUE;
	}
	Invalidate(NULL);
}

BOOL COpenGLView::OnEraseBkgnd(CDC* pDC)
{
	// TODO: Add your message handler code here and/or call default

	return TRUE;
	//return CView::OnEraseBkgnd(pDC);
}

void COpenGLView::OnMouseMove(UINT nFlags, CPoint point)
{
	if (!m_trackingMouse) {
		// Request WM_MOUSELEAVE notification
		TRACKMOUSEEVENT tme = { sizeof(TRACKMOUSEEVENT), TME_LEAVE, m_hWnd, 0 };
		::TrackMouseEvent(&tme);
		m_trackingMouse = TRUE;

		// Save original dialog title once
		CWnd* parent = GetParent();
		if (parent) parent->GetWindowText(m_savedTitle, 1024);
	}

	// Convert mouse coordinates to image coordinates
	// OpenGL scales texture by ratio: tex_coord = window_coord / ratio
	if (ratio > 0.f && t_width > 0 && t_height > 0 && im != NULL && im_pixels > 0) {
		int imgX = (int)(point.x / ratio);
		int imgY = (int)(point.y / ratio);

		// Clamp to valid texture range
		if (imgX < 0) imgX = 0;
		if (imgY < 0) imgY = 0;
		if (imgX >= t_width) imgX = t_width - 1;
		if (imgY >= t_height) imgY = t_height - 1;

		// Display row -> source row.
		if (m_verticalFlip && m_imageHeight > 0) {
			imgY = m_imageHeight - 1 - imgY;
			if (imgY < 0) imgY = 0;
		}

		// 64-bit: imgY*t_width*4 overflows int for images wider/taller than
		// ~16384, which would make the bounds check below accept a bad index.
		__int64 idx = ((__int64)imgY * t_width + imgX) * 4;
		if (idx + 2 < im_pixels * 4) {
			wchar_t buf[256];
			// Compact format: "filename (x,y) [R,G,B]"
			// _snwprintf_s with _TRUNCATE bounds the output to buf: m_savedTitle
			// can hold a long path, which would overflow the old wsprintf().
			_snwprintf_s(buf, _countof(buf), _TRUNCATE,
				L"%s (%d,%d) [%d,%d,%d]",
				m_savedTitle, imgX, imgY, im[idx], im[idx + 1], im[idx + 2]);
			CWnd* parent = GetParent();
			if (parent) parent->SetWindowText(buf);
		}
	}

	CView::OnMouseMove(nFlags, point);
}

BOOL COpenGLView::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	// Crosshair cursor for pixel selection
	::SetCursor(::LoadCursor(NULL, IDC_CROSS));
	return TRUE;
}

// Restore original title when mouse leaves the view
// (We handle this via a custom message since MFC doesn't have ON_WM_MOUSELEAVE macro)
LRESULT COpenGLView::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == WM_MOUSELEAVE) {
		m_trackingMouse = FALSE;
		if (m_savedTitle[0] != L'\0') {
			CWnd* parent = GetParent();
			if (parent) parent->SetWindowText(m_savedTitle);
		}
	}
	return CView::WindowProc(message, wParam, lParam);
}
