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

// yuvplayerDlg.cpp : implementation file
//

#include "stdafx.h"
#include "yuvplayer.h"
#include "yuvplayerDlg.h"

#include "SizeDialog.h"
#include "GoDialog.h"
#include "AboutDialog.h"

#include <math.h>
#include <io.h>
#include <sys/types.h>
#include <share.h>
#include <cwctype>

#ifdef SUPPORT_PCRE
#	include "pcre.h"
#endif

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#ifdef SUPPORT_PCRE
#	define REGEX_BUF_SIZE 10
#endif

// _read()/_write() accept only a 32-bit count. Buffers larger than that
// cannot be handled by a single call anyway (and are refused at allocation
// time on 32-bit builds); clamp instead of silently truncating __int64.
static unsigned int clamp_read_count(__int64 n)
{
	if (n < 0)
		return 0;
	if (n > (__int64)0xFFFFFFFF)
		return 0xFFFFFFFF;
	return (unsigned int)n;
}

typedef struct
{
	wchar_t* string;

	int   width;
	int   height;

	UINT  size_id;

} size_info_t;

typedef struct
{
	const wchar_t* name;
	color_format color;
	UINT color_id;
} filename_format_t;

static const filename_format_t filename_formats[] = {
	{ L"yuv420", YUV420, ID_COLOR_YUV420 },
	{ L"yuv420p", YUV420, ID_COLOR_YUV420 },
	{ L"i420", YUV420, ID_COLOR_YUV420 },
	{ L"yv12", YV12, ID_COLOR_YV12 },
	{ L"yuv422", YUV422, ID_COLOR_YUV422 },
	{ L"yuv422p", YUV422, ID_COLOR_YUV422 },
	{ L"yuv444", YUV444, ID_COLOR_YUV444 },
	{ L"yuv444p", YUV444, ID_COLOR_YUV444 },
	{ L"packed_yuv444", PACKED_YUV444, ID_COLOR_PACKEDYUV444 },
	{ L"packedyuv444", PACKED_YUV444, ID_COLOR_PACKEDYUV444 },
	{ L"uyvy", UYVY, ID_COLOR_UYVY },
	{ L"yuyv", YUYV, ID_COLOR_YUYV },
	{ L"yuy2", YUYV, ID_COLOR_YUYV },
	{ L"yvyu", YVYU, ID_COLOR_YVYU },
	{ L"vyuy", VYUY, ID_COLOR_VYUY },
	{ L"nv12", NV12, ID_COLOR_NV12 },
	{ L"nv21", NV21, ID_COLOR_NV21 },
	{ L"nv16", NV16, ID_COLOR_NV16 },
	{ L"nv61", NV61, ID_COLOR_NV61 },
	{ L"nv24", NV24, ID_COLOR_NV24 },
	{ L"nv42", NV42, ID_COLOR_NV42 },
	{ L"p010", P010, ID_COLOR_P010 },
	{ L"p010le", P010, ID_COLOR_P010 },
	{ L"yuv420_10le", YUV420_10LE, ID_COLOR_YUV420_10LE },
	{ L"yuv420_10be", YUV420_10BE, ID_COLOR_YUV420_10BE },
	{ L"yuv444_10le", YUV444_10LE, ID_COLOR_YUV444_10LE },
	{ L"yuv444_10be", YUV444_10BE, ID_COLOR_YUV444_10BE },
	{ L"yuv420_12le", YUV420_12LE, ID_COLOR_YUV420_12LE },
	{ L"yuv420_12be", YUV420_12BE, ID_COLOR_YUV420_12BE },
	{ L"yuv420_16le", YUV420_16LE, ID_COLOR_YUV420_16LE },
	{ L"yuv420_16be", YUV420_16BE, ID_COLOR_YUV420_16BE },
	{ L"yuv420p10le", YUV420_10LE, ID_COLOR_YUV420_10LE },
	{ L"yuv420p10be", YUV420_10BE, ID_COLOR_YUV420_10BE },
	{ L"yuv444p10le", YUV444_10LE, ID_COLOR_YUV444_10LE },
	{ L"yuv444p10be", YUV444_10BE, ID_COLOR_YUV444_10BE },
	{ L"yuv420p12le", YUV420_12LE, ID_COLOR_YUV420_12LE },
	{ L"yuv420p12be", YUV420_12BE, ID_COLOR_YUV420_12BE },
	{ L"yuv420p16le", YUV420_16LE, ID_COLOR_YUV420_16LE },
	{ L"yuv420p16be", YUV420_16BE, ID_COLOR_YUV420_16BE },
	{ L"rgb", RGB24, ID_COLOR_RGB24 },
	{ L"rgb24", RGB24, ID_COLOR_RGB24 },
	{ L"rgb888", RGB24, ID_COLOR_RGB24 },
	{ L"rgb32", RGB32, ID_COLOR_RGB32 },
	{ L"rgba", RGB32, ID_COLOR_RGB32 },
	{ L"rgba8888", RGB32, ID_COLOR_RGB32 },
	{ L"rgb16", RGB16, ID_COLOR_RGB16 },
	{ L"rgb565", RGB16, ID_COLOR_RGB16 },
	{ L"rgb555", RGB555, ID_COLOR_RGB555 },
	{ L"rgba5551", RGBA5551, ID_COLOR_RGBA5551 },
	{ L"bgr", BGR24, ID_COLOR_BGR24 },
	{ L"bgr24", BGR24, ID_COLOR_BGR24 },
	{ L"bgr888", BGR24, ID_COLOR_BGR24 },
	{ L"bgr32", BGR32, ID_COLOR_BGR32 },
	{ L"bgra", BGR32, ID_COLOR_BGR32 },
	{ L"bgra8888", BGR32, ID_COLOR_BGR32 },
	{ L"bgr16", BGR16, ID_COLOR_BGR16 },
	{ L"bgr565", BGR16, ID_COLOR_BGR16 },
	{ L"bgr555", BGR555, ID_COLOR_BGR555 },
	{ L"rgb48", RGB48, ID_COLOR_RGB48 },
	{ L"rgba64", RGBA64, ID_COLOR_RGBA64 },
	{ L"y", YYY, ID_COLOR_Y },
	{ L"gray", YYY, ID_COLOR_Y },
	{ L"gray8", YYY, ID_COLOR_Y },
	{ L"gray16", GRAY16, ID_COLOR_GRAY16 },
};

// An explicit bit-depth marker the table does not cover, e.g. "10bit" or "16le".
static bool is_bit_depth_token(const wchar_t* p, const wchar_t* limit)
{
	int digits = 0;
	while (p + digits < limit && iswdigit(static_cast<wint_t>(p[digits])))
		++digits;

	if (digits != 2)
		return false;

	const int value = (p[0] - L'0') * 10 + (p[1] - L'0');
	const wchar_t* q = p + 2;
	if (q == limit || (value != 10 && value != 12 && value != 16))
		return false;

	wchar_t suffix[4] = { 0, 0, 0, 0 };
	for (int i = 0; i < 3 && q + i < limit; ++i)
		suffix[i] = static_cast<wchar_t>(towlower(static_cast<wint_t>(q[i])));
	return wcscmp(suffix, L"bit") == 0 || wcscmp(suffix, L"le") == 0
		|| wcscmp(suffix, L"be") == 0;
}

// Formats whose name already states their depth.
static bool has_native_bit_depth(color_format color)
{
	switch (color) {
	case P010:
	case YUV420_10LE: case YUV420_10BE:
	case YUV444_10LE: case YUV444_10BE:
	case YUV420_12LE: case YUV420_12BE:
	case YUV420_16LE: case YUV420_16BE:
	case RGB16: case RGB555: case RGBA5551:
	case BGR16: case BGR555:
	case RGB48: case RGBA64: case GRAY16:
		return true;
	default:
		return false;
	}
}

static const wchar_t* next_token(const wchar_t* p, const wchar_t* limit)
{
	while (p < limit && !iswalnum(static_cast<wint_t>(*p)))
		++p;
	return p < limit ? p : NULL;
}

static const wchar_t* token_end(const wchar_t* p, const wchar_t* limit)
{
	while (p < limit && iswalnum(static_cast<wint_t>(*p)))
		++p;
	return p;
}

static const filename_format_t* guess_filename_format(const wchar_t* path)
{
	const wchar_t* file = path;
	for (const wchar_t* p = path; *p; ++p) {
		if (*p == L'\\' || *p == L'/')
			file = p + 1;
	}

	const wchar_t* end = file + wcslen(file);
	const wchar_t* extension = wcsrchr(file, L'.');
	// pass 0: multi-char names; pass 1: single-char fallback ("y" only fires
	// when no other token matched anywhere in the filename or extension)
	for (int pass = 0; pass < 2; ++pass) {
		for (int part = 0; part < 2; ++part) {
			const wchar_t* begin = part == 0 ? file : (extension ? extension + 1 : end);
			const wchar_t* limit = part == 0 && extension ? extension : end;
			for (const wchar_t* p = begin; p < limit; ++p) {
				if (p != begin && iswalnum(static_cast<wint_t>(p[-1])))
					continue;

				const filename_format_t* best = NULL;
				size_t best_len = 0;
				for (size_t i = 0; i < sizeof(filename_formats) / sizeof(filename_formats[0]); ++i) {
					const filename_format_t* format = &filename_formats[i];
					size_t len = wcslen(format->name);
					if ((pass == 0) == (len == 1)
						|| len <= best_len || len > static_cast<size_t>(limit - p)
						|| (p + len < limit && iswalnum(static_cast<wint_t>(p[len]))))
						continue;

					size_t j = 0;
					while (j < len && towlower(static_cast<wint_t>(p[j])) == format->name[j])
						++j;
					if (j == len) {
						best = format;
						best_len = len;
					}
				}
				if (best) {
					const wchar_t* q = p + best_len;
					const wchar_t* tok_limit = limit;
					const wchar_t* next = q < limit ? next_token(q, limit) : NULL;
					if (q == limit && part == 0 && extension) {
						next = next_token(extension + 1, end);
						tok_limit = end;
					}

					const wchar_t* prev_end = p;
					while (prev_end > begin && !iswalnum(static_cast<wint_t>(prev_end[-1])))
						--prev_end;
					const wchar_t* prev = prev_end;
					while (prev > begin && iswalnum(static_cast<wint_t>(prev[-1])))
						--prev;

					if (!has_native_bit_depth(best->color)
						&& ((next != NULL && is_bit_depth_token(next, token_end(next, tok_limit)))
							|| (prev < prev_end && is_bit_depth_token(prev, prev_end)))) {
						// Skip the token so "yuv444" is not matched inside "packed_yuv444".
						p = q - 1;
						continue;
					}
					return best;
				}
			}
		}
	}
	return NULL;
}

#ifdef SUPPORT_PCRE
static const size_info_t size_info[] = {
	{ L"8K", 7680, 4320, ID_SIZE_8K },
	{ L"4K", 3840, 2160, ID_SIZE_4K },
	{ L"1440p", 2560, 1440, ID_SIZE_WQHD },
	{ L"1080p", 1920, 1080, ID_SIZE_FHD },
	{ L"720p", 1280, 720, ID_SIZE_HD },
	{ L"wvga", 832, 480, ID_SIZE_WVGA },
	{ L"wqvga", 416, 240, ID_SIZE_WQVGA },
	{ L"vga", 640, 480, ID_SIZE_VGA },
	{ L"qcif", 176, 144, ID_SIZE_QCIF },
	{ L"cif", 352, 288, ID_SIZE_CIF },

	// end delimiter
	{ NULL, 0, 0, 0 }
};
#else
// in near future, update me to PCRE
static const size_info_t size_info[] = {
	{ L"7680x4320",7680, 4320, ID_SIZE_8K },
	{ L"8k", 7680, 4320, ID_SIZE_8K },

	{ L"3840x2160", 3840, 2160, ID_SIZE_4K },
	{ L"4k", 3840, 2160, ID_SIZE_4K },

	{ L"2560x1440", 2560, 1440, ID_SIZE_WQHD },
	{ L"1440p", 2560, 1440, ID_SIZE_WQHD },

	{ L"1920x1080", 1920, 1080, ID_SIZE_FHD },
	{ L"1080p", 1920, 1080, ID_SIZE_FHD },

	{ L"1280x720", 1280, 720, ID_SIZE_HD },
	{ L"720p", 1280, 720, ID_SIZE_HD },

	{ L"832x480", 832, 480, ID_SIZE_WVGA },
	{ L"wvga", 832, 480, ID_SIZE_WVGA },

	{ L"416x240", 416, 240, ID_SIZE_WQVGA },
	{ L"wqvga", 416, 240, ID_SIZE_WQVGA },

	{ L"640x480", 640, 480, ID_SIZE_VGA },
	{ L"vga", 640, 480, ID_SIZE_VGA },

	{ L"176x144", 176, 144, ID_SIZE_QCIF },
	{ L"qcif", 176, 144, ID_SIZE_QCIF },

	{ L"352x288", 352, 288, ID_SIZE_CIF },
	{ L"cif", 352, 288, ID_SIZE_CIF },

	{ L"192x256", 192, 256, ID_SIZE_192X256 },

	{ L"3840x2160", 3840, 2160, ID_SIZE_CUSTOM },
	{ L"1920x1088", 1920, 1088, ID_SIZE_CUSTOM },
	{ L"2560x1600", 2560, 1600, ID_SIZE_CUSTOM },

	{ L"1440x1920", 1440, 1920, ID_SIZE_PHONE_FHD1 },
	{ L"1080x1920", 1080, 1920, ID_SIZE_PHONE_FHD2 },	  // 16:9，Full HD
	{ L"720x1080",  720,  1080, ID_SIZE_CUSTOM },  // 3:2，早期设备 / 部分厂商缩放录屏
	{ L"720x1280",  720,  1280, ID_SIZE_CUSTOM },  // 16:9，720p 传统比例
	{ L"720x1440",  720,  1440, ID_SIZE_CUSTOM },  // 18:9，低端全面屏
	{ L"720x1600",  720,  1600, ID_SIZE_CUSTOM },  // 20:9，入门级全面屏
	{ L"828x1792",  828,  1792, ID_SIZE_CUSTOM },  // 19.5:9，iPhone XR 原生分辨率
	{ L"1000x2248", 1000, 2248, ID_SIZE_CUSTOM },  // ≈19.5:9，Android 非标准录屏输出
	{ L"1080x2160", 1080, 2160, ID_SIZE_CUSTOM },  // 18:9，早期全面屏主流
	{ L"1080x2316", 1080, 2316, ID_SIZE_CUSTOM },  // ≈19.3:9，部分厂商裁剪录屏
	{ L"1080x2340", 1080, 2340, ID_SIZE_CUSTOM },  // 19.5:9，Android 主流比例
	{ L"1080x2400", 1080, 2400, ID_SIZE_CUSTOM },  // 20:9，当前 Android 主流
	{ L"1080x2520", 1080, 2520, ID_SIZE_CUSTOM },  // 21:9，索尼 Xperia 系
	{ L"1080x2560", 1080, 2560, ID_SIZE_CUSTOM },  // ≈21:9，超长屏 / 非严格标准
	{ L"1125x2436", 1125, 2436, ID_SIZE_CUSTOM },  // 19.5:9，iPhone X / XS
	{ L"1242x2688", 1242, 2688, ID_SIZE_CUSTOM },  // 19.5:9，iPhone XS Max
	{ L"1440x2560", 1440, 2560, ID_SIZE_CUSTOM },  // 16:9，QHD
	{ L"1440x2880", 1440, 2880, ID_SIZE_CUSTOM },  // 18:9，QHD+ 全面屏
	{ L"1440x3040", 1440, 3040, ID_SIZE_CUSTOM },  // ≈19:9，部分 Android 旗舰
	{ L"1440x3120", 1440, 3120, ID_SIZE_CUSTOM },  // 19.5:9，QHD+ 全面屏
	{ L"1440x3200", 1440, 3200, ID_SIZE_CUSTOM },  // 20:9，高端 Android 主流
	{ L"1440x3360", 1440, 3360, ID_SIZE_CUSTOM },  // 21:9，超长屏旗舰

	// end delimiter
	{ NULL, 0, 0, 0 }
};
#endif

// CyuvplayerDlg dialog
CyuvplayerDlg::CyuvplayerDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CyuvplayerDlg::IDD, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);

	y = u = v = rgba = misc = segment = NULL;
	m_color = YUV420;

	fd = -1;
	ratio = 0.5;
	m_minZoom = 0.125f;
	m_fitToWindow = TRUE;
	m_forceRealloc = FALSE;
	width = height = 0;
	t_width = t_height = 0;

	segment_option = 0;

	count = cur = 0;
	started = FALSE;

	// New options
	m_colorRange = COLOR_RANGE_LIMITED;
	m_colorMatrix = COLOR_MATRIX_BT601;
	m_verticalFlip = FALSE;

	InitYuv2rgbLUT();

	filename = new wchar_t[MAX_PATH_LEN];
	wsprintf(filename, L"%s", L"YUV player");

	OpenGLView = new COpenGLView;
}

void CyuvplayerDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_SLIDER, m_slider);
	DDX_Control(pDX, IDC_VIEW, m_view);
}

BEGIN_MESSAGE_MAP(CyuvplayerDlg, CDialog)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	//}}AFX_MSG_MAP
	ON_BN_CLICKED(IDC_OPEN, &CyuvplayerDlg::OnOpen)
	ON_COMMAND(ID_OPEN, &CyuvplayerDlg::OnOpen)
	ON_COMMAND(ID_FILE_RELOAD, &CyuvplayerDlg::OnFileReload)
	ON_COMMAND(ID_FILE_EXIT, &CyuvplayerDlg::OnFileExit)
	ON_COMMAND(ID_FRAME_PREV, &CyuvplayerDlg::OnFramePrev)
	ON_COMMAND(ID_FRAME_NEXT, &CyuvplayerDlg::OnFrameNext)
	ON_COMMAND(ID_HELP_ABOUT, &CyuvplayerDlg::OnHelpAbout)

	ON_COMMAND_RANGE(ID_SIZE_START,  ID_SIZE_END,  OnSizeChange)
	ON_COMMAND_RANGE(ID_COLOR_START, ID_COLOR_END, OnColor)
	ON_COMMAND_RANGE(ID_ZOOM_START,  ID_ZOOM_END,  OnZoom)
	ON_COMMAND_RANGE(ID_SEGMENT_START, ID_SEGMENT_END, OnSegment)
	ON_COMMAND_RANGE(ID_RANGE_START, ID_RANGE_END, OnColorRange)
	ON_COMMAND_RANGE(ID_MATRIX_START, ID_MATRIX_END, OnColorMatrix)
	ON_COMMAND(ID_FLIP_VERTICAL, &CyuvplayerDlg::OnVerticalFlip)

	ON_BN_CLICKED(IDC_REWIND, &CyuvplayerDlg::OnBnClickedRewind)
	ON_BN_CLICKED(IDC_PLAY, &CyuvplayerDlg::OnBnClickedPlay)
	ON_BN_CLICKED(IDC_STOP, &CyuvplayerDlg::OnBnClickedStop)
	ON_BN_CLICKED(IDC_FFORWARD, &CyuvplayerDlg::OnBnClickedFforward)

	ON_WM_TIMER()
	ON_WM_DESTROY()
	ON_WM_DROPFILES()
	ON_COMMAND(ID_FILE_GO, &CyuvplayerDlg::OnFileGo)
	ON_WM_CONTEXTMENU()
	ON_WM_HSCROLL()
	ON_COMMAND(ID_CMENU_SAVE_LUMINANCE, &CyuvplayerDlg::OnCmenuSaveLuminance)
	ON_COMMAND(ID_CMENU_SAVE_YUV444, &CyuvplayerDlg::OnCmenuSaveYuv444)
	ON_COMMAND(ID_CMENU_SAVE_YUV422, &CyuvplayerDlg::OnCmenuSaveYuv422)
	ON_COMMAND(ID_CMENU_SAVE_YUV420, &CyuvplayerDlg::OnCmenuSaveYuv420)
	ON_COMMAND(ID_CMENU_SAVE_RGB, &CyuvplayerDlg::OnCmenuSaveRgb)
END_MESSAGE_MAP()


// CyuvplayerDlg message handlers

BOOL CyuvplayerDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	CRect rect;

	m_view.GetWindowRect(rect);
	ScreenToClient(rect);

	OpenGLView->Create(NULL,NULL,WS_CHILD|WS_CLIPSIBLINGS|WS_CLIPCHILDREN|WS_VISIBLE, rect, this, 0);

	menu = GetMenu();
	DragAcceptFiles();

	// TODO: Add extra initialization here
	m_open_btn.AutoLoad( IDC_OPEN, this );
	m_rewind_btn.AutoLoad( IDC_REWIND, this );
	m_play_btn.AutoLoad( IDC_PLAY, this );
	m_stop_btn.AutoLoad( IDC_STOP, this );
	m_fforward_btn.AutoLoad( IDC_FFORWARD, this );
	
	m_open_btn.SetWindowPos(NULL, 0, 0, 16,16, 0 ) ;

	customDlg = new CSizeDialog;

	Resize( DEFAULT_WIDTH * 2, DEFAULT_HEIGHT * 2);

	if( __argc == 2 )	
		FileOpen( __targv[1] );

	return TRUE;  // return TRUE  unless you set the focus to a control
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CyuvplayerDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();

	}
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CyuvplayerDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}


void CyuvplayerDlg::GetWorkArea(CRect& rect)
{
	rect.SetRectEmpty();
	HMONITOR hMon = MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST);
	MONITORINFO mi;
	mi.cbSize = sizeof(mi);
	if (GetMonitorInfo(hMon, &mi)) {
		rect = mi.rcWork;
	}
	else {
		SystemParametersInfo(SPI_GETWORKAREA, 0, &rect, 0);
	}
}

void CyuvplayerDlg::Resize(int imageWidth, int imageHeight)
{
	const int w = 16;
	const int h = 16;

	int new_t_width = 2;
	while (new_t_width < imageWidth) new_t_width *= 2;
	int new_t_height = 2;
	while (new_t_height < imageHeight) new_t_height *= 2;

	// Rebuild buffers and reload only when image geometry changes.
	// Zooming just changes the layout/transform, so avoid re-decoding frames.
	BOOL geomChanged = (m_forceRealloc || this->width != imageWidth || this->height != imageHeight ||
	                    t_width != new_t_width || t_height != new_t_height ||
	                    y == NULL);
	m_forceRealloc = FALSE;

	this->width  = imageWidth;
	this->height = imageHeight;
	t_width = new_t_width;
	t_height = new_t_height;

	if (geomChanged) {
		// (Re)allocate all frame buffers with exact sizes for the new geometry/format
		AllocBuffers();
		UpdateParameter();
	}

	// Maximum view area inside the current monitor's work area
	CRect work;
	GetWorkArea(work);

	CRect winRect, clientRect;
	GetWindowRect(&winRect);
	GetClientRect(&clientRect);
	int frameW = winRect.Width() - clientRect.Width();
	int frameH = winRect.Height() - clientRect.Height();
	int maxViewW = work.Width() - frameW;
	int maxViewH = work.Height() - frameH - h - MARGIN;
	if (maxViewW < 64) maxViewW = 64;
	if (maxViewH < 64) maxViewH = 64;

	float fitScale = (float)maxViewW / imageWidth;
	float fitScaleY = (float)maxViewH / imageHeight;
	if (fitScaleY < fitScale) fitScale = fitScaleY;
	if (fitScale > 1.0f) fitScale = 1.0f;

	// Fit the whole frame into the work area (never upscale above 1:1)
	int fitViewW = (int)(imageWidth * fitScale + 0.5f);
	int fitViewH = (int)(imageHeight * fitScale + 0.5f);
	if (fitViewW > maxViewW) fitViewW = maxViewW;
	if (fitViewH > maxViewH) fitViewH = maxViewH;
	if (fitViewW < 1) fitViewW = 1;
	if (fitViewH < 1) fitViewH = 1;

	float fitSx = (float)fitViewW / imageWidth;
	float fitSy = (float)fitViewH / imageHeight;
	float actualFit = (fitSx < fitSy) ? fitSx : fitSy;
	if (actualFit > 1.0f) actualFit = 1.0f;
	// Large images may fit below the 1:8 manual minimum; allow zooming out below Fit.
	m_minZoom = (actualFit < 0.125f) ? actualFit * 0.25f : 0.125f;

	float scale;
	int viewW, viewH;

	if (m_fitToWindow) {
		viewW = fitViewW;
		viewH = fitViewH;
		scale = actualFit;
	}
	else {
		scale = ratio;
		viewW = (int)(imageWidth * scale + 0.5f);
		viewH = (int)(imageHeight * scale + 0.5f);

		// Cap the window to the work area; overflowing parts are panned by dragging
		if (viewW > maxViewW) viewW = maxViewW;
		if (viewH > maxViewH) viewH = maxViewH;
		if (viewW < 1) viewW = 1;
		if (viewH < 1) viewH = 1;
	}
	ratio = scale;

	int windowW = viewW + frameW;
	int windowH = viewH + frameH + h + MARGIN;

	// Keep the resized window inside the work area
	int winX = winRect.left;
	int winY = winRect.top;
	if (winX + windowW > work.right) winX = work.right - windowW;
	if (winX < work.left) winX = work.left;
	if (winY + windowH > work.bottom) winY = work.bottom - windowH;
	if (winY < work.top) winY = work.top;

	SetWindowPos(NULL, winX, winY, windowW, windowH, SWP_NOZORDER | SWP_NOACTIVATE);

	m_view.SetWindowPos(NULL, 0, 0, viewW, viewH, SWP_NOZORDER | SWP_NOACTIVATE);
	OpenGLView->SetWindowPos(NULL, 0, 0, viewW, viewH, SWP_NOZORDER | SWP_NOACTIVATE);

	int sliderW = viewW - 5 * w - 2 * MARGIN;
	if (sliderW < 10) sliderW = 10;

	m_open_btn.SetWindowPos(	NULL, 0,       viewH + MARGIN, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
	m_rewind_btn.SetWindowPos(	NULL, w,       viewH + MARGIN, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
	m_play_btn.SetWindowPos(	NULL, w * 2,   viewH + MARGIN, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
	m_stop_btn.SetWindowPos(	NULL, w * 3,   viewH + MARGIN, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
	m_fforward_btn.SetWindowPos(NULL, w * 4,  viewH + MARGIN, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
	m_slider.SetWindowPos(		NULL, w * 5 + MARGIN, viewH + MARGIN, sliderW, h, SWP_NOZORDER | SWP_NOACTIVATE);

	OpenGLView->SetParam(imageWidth, imageHeight, t_width, t_height, scale);

	if (geomChanged) {
		DrawSegment();
		LoadFrame();
	}
	else {
		OpenGLView->Invalidate(FALSE);
	}

	UpdateZoomMenuChecks();
}

void CyuvplayerDlg::OnOpen()
{
	// TODO: Add your command handler code here
	CFileDialog	dlg(
			TRUE, _T("YUV"), NULL,
			OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT|OFN_ALLOWMULTISELECT, 
			_T("All Supported (*.yuv*;*.raw;*.img;*.rgb*;*.bgr*;*.gray*;*.nv*;*.p010*;*.i420;*.yv12;*.uyvy;*.yuyv;*.yuy2;*.yvyu;*.vyuy)|*.yuv*;*.raw;*.img;*.rgb*;*.bgr*;*.gray*;*.nv*;*.p010*;*.i420;*.yv12;*.uyvy;*.yuyv;*.yuy2;*.yvyu;*.vyuy|")
			_T("YUV Files (*.yuv*;*.i420;*.yv12;*.uyvy;*.yuyv;*.yuy2;*.yvyu;*.vyuy)|*.yuv*;*.i420;*.yv12;*.uyvy;*.yuyv;*.yuy2;*.yvyu;*.vyuy|")
			_T("Raw Image (*.raw;*.img)|*.raw;*.img|")
			_T("RGB/BGR (*.rgb*;*.bgr*)|*.rgb*;*.bgr*|")
			_T("Grayscale (*.gray*)|*.gray*|")
			_T("High Bit-depth (*.yuv*10*;*.yuv*12*;*.yuv*16*;*.p010*;*.rgb48;*.rgba64;*.gray16)|*.yuv*10*;*.yuv*12*;*.yuv*16*;*.p010*;*.rgb48;*.rgba64;*.gray16|")
			_T("Semi-planar (*.nv*;*.p010*)|*.nv*;*.p010*|")
			_T("All Files (*.*)|*.*|")
			);

	if( IDOK != dlg.DoModal() )
		return;	

	CString cpathname = dlg.GetPathName();
	wchar_t* path = cpathname.GetBuffer(0);

	FileOpen( path );

	cpathname.ReleaseBuffer();
}

void CyuvplayerDlg::OnFileReload()
{
	UpdateParameter();
	LoadFrame();
}

void CyuvplayerDlg::OnSizeChange(UINT nID )
{

	// TODO: Add your command handler code here
	int i;

	BOOL prevChecked[ID_SIZE_END - ID_SIZE_START + 1];
	for (i = ID_SIZE_START ; i <= ID_SIZE_END ; i++) {
			prevChecked[i - ID_SIZE_START] = (menu->GetMenuState(i, MF_BYCOMMAND) & MF_CHECKED) != 0;
			menu->CheckMenuItem(i,	MF_UNCHECKED);
	}

	// Switching resolution shows the whole frame fitted to the screen
	BOOL prevFit = m_fitToWindow;
	m_fitToWindow = TRUE;

	switch( nID ){
		case ID_SIZE_8K:
			menu->CheckMenuItem(ID_SIZE_8K, MF_CHECKED);
			Resize(7680, 4320);
			return;

		case ID_SIZE_4K:
			menu->CheckMenuItem(ID_SIZE_4K, MF_CHECKED);
			Resize(3840, 2160);
			return;

		case ID_SIZE_WQHD:
			menu->CheckMenuItem(ID_SIZE_WQHD, MF_CHECKED);
			Resize(2560, 1440);
			return;

		case ID_SIZE_PHONE_FHD1:
			menu->CheckMenuItem(ID_SIZE_PHONE_FHD1, MF_CHECKED);
			Resize( 1440, 1920 );
			return;

		case ID_SIZE_PHONE_FHD2:
			menu->CheckMenuItem(ID_SIZE_PHONE_FHD2, MF_CHECKED);
			Resize( 1080, 1920 );
			return;

		case ID_SIZE_FHD:
			menu->CheckMenuItem(ID_SIZE_FHD, MF_CHECKED);
			Resize( 1920, 1080 );
			return;
		
		case ID_SIZE_HD:
			menu->CheckMenuItem(ID_SIZE_HD,	MF_CHECKED);
			Resize( 1280, 720 );
			return;	

		case ID_SIZE_VGA:
			menu->CheckMenuItem( ID_SIZE_VGA,	MF_CHECKED);
			Resize( 640, 480 );
			return;
			
		case ID_SIZE_WVGA:
			menu->CheckMenuItem( ID_SIZE_WVGA,	MF_CHECKED);
			Resize( 832, 480 );
			return;

		case ID_SIZE_WQVGA:
			menu->CheckMenuItem( ID_SIZE_WQVGA,	MF_CHECKED);
			Resize( 416, 240 );
			return;

		case ID_SIZE_CIF:
			menu->CheckMenuItem( ID_SIZE_CIF,	MF_CHECKED);
			Resize( 352, 288 );
			return;

		case ID_SIZE_QCIF:
			menu->CheckMenuItem( ID_SIZE_QCIF,	MF_CHECKED);
			Resize( 176, 144 );
			return;

        case ID_SIZE_192X256:
			menu->CheckMenuItem( ID_SIZE_192X256,	MF_CHECKED);
			Resize( 192, 256 );
			return;

	}

	// custom resolution window 
	if( customDlg->DoModal() != IDOK ) {
		for (i = ID_SIZE_START ; i <= ID_SIZE_END ; i++)
			if (prevChecked[i - ID_SIZE_START])
				menu->CheckMenuItem(i, MF_CHECKED);
		m_fitToWindow = prevFit;
		UpdateZoomMenuChecks();
		return;
	}

	menu->CheckMenuItem( ID_SIZE_CUSTOM,MF_CHECKED);

	Resize( customDlg->width, customDlg->height );
}

void CyuvplayerDlg::OnZoom(UINT nID )
{
	switch( nID ){
		case ID_ZOOM_FIT:
			ApplyZoom(1.0f, TRUE);
			return;

		case ID_ZOOM_41:
			ApplyZoom(4.0f, FALSE);
			return;

		case ID_ZOOM_21:
			ApplyZoom(2.0f, FALSE);
			return;

		case ID_ZOOM_11:
			ApplyZoom(1.0f, FALSE);
			return;

		case ID_ZOOM_12:
			ApplyZoom(0.5f, FALSE);
			return;

		case ID_ZOOM_14:
			ApplyZoom(0.25f, FALSE);
			return;

		case ID_ZOOM_18:
			ApplyZoom(0.125f, FALSE);
			return;
	}
}

void CyuvplayerDlg::ApplyZoom(float scale, BOOL fit, const CPoint* screenAnchor)
{
	if (screenAnchor != NULL && !fit) {
		// Wheel zoom: keep the view size fixed and scale around the cursor
		CPoint vp = *screenAnchor;
		OpenGLView->ScreenToClient(&vp);
		float imgX, imgY;
		OpenGLView->ViewToImage(vp.x, vp.y, &imgX, &imgY);

		m_fitToWindow = FALSE;
		if (scale < m_minZoom) scale = m_minZoom;
		if (scale > 4.0f) scale = 4.0f;
		ratio = scale;

		OpenGLView->SetScaleAt(ratio, imgX, imgY, vp.x, vp.y);
		UpdateZoomMenuChecks();
		return;
	}

	m_fitToWindow = fit;
	if (!fit) {
		if (scale < m_minZoom) scale = m_minZoom;
		if (scale > 4.0f) scale = 4.0f;
		ratio = scale;
	}

	Resize(width, height);
}

void CyuvplayerDlg::ZoomStep(BOOL zoomIn)
{
	static const float kSteps[] = { 0.125f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f };
	const int n = sizeof(kSteps) / sizeof(kSteps[0]);
	float cur = ratio;
	float target = 0.0f;

	if (zoomIn) {
		if (cur < kSteps[0]) {
			target = cur * 1.25f;
			if (target > kSteps[0]) target = kSteps[0];
		}
		else {
			for (int i = 0; i < n; i++) {
				if (kSteps[i] > cur + 0.001f) { target = kSteps[i]; break; }
			}
		}
	}
	else {
		for (int i = n - 1; i >= 0; i--) {
			if (kSteps[i] < cur - 0.001f) { target = kSteps[i]; break; }
		}
		if (target == 0.0f) {
			target = cur * 0.8f;
			if (cur > kSteps[0] && target < kSteps[0]) target = kSteps[0];
			if (target < m_minZoom) target = m_minZoom;
			if (target > cur - 0.0001f) target = 0.0f;
		}
	}

	if (target > 0.0f)
		ApplyZoom(target, FALSE);
}

void CyuvplayerDlg::UpdateZoomMenuChecks(void)
{
	for (int i = ID_ZOOM_START; i <= ID_ZOOM_END; i++)
		menu->CheckMenuItem(i, MF_UNCHECKED);

	if (m_fitToWindow) {
		menu->CheckMenuItem(ID_ZOOM_FIT, MF_CHECKED);
		return;
	}

	struct zoom_item_t { UINT id; float value; };
	static const zoom_item_t items[] = {
		{ ID_ZOOM_41, 4.0f }, { ID_ZOOM_21, 2.0f }, { ID_ZOOM_11, 1.0f },
		{ ID_ZOOM_12, 0.5f }, { ID_ZOOM_14, 0.25f }, { ID_ZOOM_18, 0.125f }
	};
	for (int i = 0; i < (int)(sizeof(items) / sizeof(items[0])); i++) {
		if (fabs(ratio - items[i].value) < 0.0001f) {
			menu->CheckMenuItem(items[i].id, MF_CHECKED);
			break;
		}
	}
}

void CyuvplayerDlg::OnSegment(UINT nID )
{

	// TODO: Add your command handler code here
	switch( nID ){
		case ID_SEGMENT_64X64:
			if (segment_option & SEGMENT64x64)
			{
				menu->CheckMenuItem( ID_SEGMENT_64X64, MF_UNCHECKED);
				segment_option ^= SEGMENT64x64;
			}
			else
			{
				menu->CheckMenuItem( ID_SEGMENT_64X64, MF_CHECKED);
				segment_option |= SEGMENT64x64;
			}
			break;
			
		case ID_SEGMENT_32X32:
			if (segment_option & SEGMENT32x32)
			{
				menu->CheckMenuItem( ID_SEGMENT_32X32, MF_UNCHECKED);
				segment_option ^= SEGMENT32x32;
			}
			else
			{
				menu->CheckMenuItem( ID_SEGMENT_32X32, MF_CHECKED);
				segment_option |= SEGMENT32x32;
			}
			break;

		case ID_SEGMENT_16X16:
			if (segment_option & SEGMENT16x16)
			{
				menu->CheckMenuItem( ID_SEGMENT_16X16, MF_UNCHECKED);
				segment_option ^= SEGMENT16x16;
			}
			else
			{
				menu->CheckMenuItem( ID_SEGMENT_16X16, MF_CHECKED);
				segment_option |= SEGMENT16x16;
			}
			break;
	}

	DrawSegment();

}

// ========== Color Range: Limited / Full ==========
void CyuvplayerDlg::OnColorRange(UINT nID)
{
	switch (nID) {
	case ID_RANGE_LIMITED:
		menu->CheckMenuItem(ID_RANGE_LIMITED, MF_CHECKED);
		menu->CheckMenuItem(ID_RANGE_FULL, MF_UNCHECKED);
		m_colorRange = COLOR_RANGE_LIMITED;
		break;
	case ID_RANGE_FULL:
		menu->CheckMenuItem(ID_RANGE_LIMITED, MF_UNCHECKED);
		menu->CheckMenuItem(ID_RANGE_FULL, MF_CHECKED);
		m_colorRange = COLOR_RANGE_FULL;
		break;
	}
	InitYuv2rgbLUT();
	LoadFrame();
}

// ========== Color Matrix: BT.601 / BT.709 / BT.2020 ==========
void CyuvplayerDlg::OnColorMatrix(UINT nID)
{
	int i;
	for (i = ID_MATRIX_START; i <= ID_MATRIX_END; i++)
		menu->CheckMenuItem(i, MF_UNCHECKED);

	switch (nID) {
	case ID_MATRIX_BT601:
		menu->CheckMenuItem(ID_MATRIX_BT601, MF_CHECKED);
		m_colorMatrix = COLOR_MATRIX_BT601;
		break;
	case ID_MATRIX_BT709:
		menu->CheckMenuItem(ID_MATRIX_BT709, MF_CHECKED);
		m_colorMatrix = COLOR_MATRIX_BT709;
		break;
	case ID_MATRIX_BT2020:
		menu->CheckMenuItem(ID_MATRIX_BT2020, MF_CHECKED);
		m_colorMatrix = COLOR_MATRIX_BT2020;
		break;
	}
	InitYuv2rgbLUT();
	LoadFrame();
}

// ========== Vertical Flip Toggle ==========
void CyuvplayerDlg::OnVerticalFlip()
{
	m_verticalFlip = !m_verticalFlip;
	menu->CheckMenuItem(ID_FLIP_VERTICAL, m_verticalFlip ? MF_CHECKED : MF_UNCHECKED);
	OpenGLView->SetFlip(m_verticalFlip);
	OpenGLView->Invalidate(NULL);
}

// ========== Initialize yuv2rgb Lookup Tables ==========
// Pre-compute multiplication tables for the selected color matrix and range.
// This eliminates per-pixel subtractions and multiplications in the inner loop.
void CyuvplayerDlg::InitYuv2rgbLUT(void)
{
	int i;
	int cy, cr, cgv, cgu, cb; // fixed-point coefficients (shift 8)
	int y_offset;

	if (m_colorRange == COLOR_RANGE_FULL) {
		y_offset = 0;
		// Full range: 1.0 * 256 = 256
		cy = 256;
	}
	else {
		y_offset = 16;
		// Limited range: 255/219 * 256 ≈ 298
		cy = 298;
	}
	m_y_offset = y_offset;

	// Select matrix coefficients (chroma always use 256/224 scaling for limited range)
	switch (m_colorMatrix) {
	case COLOR_MATRIX_BT709:
		// BT.709: Kr=0.2126, Kg=0.7152, Kb=0.0722
		if (m_colorRange == COLOR_RANGE_FULL) {
			cr = 403;  cgv = -120; cgu = -48;  cb = 475;
		} else {
			cr = 461;  cgv = -137; cgu = -55;  cb = 543;
		}
		break;
	case COLOR_MATRIX_BT2020:
		// BT.2020: Kr=0.2627, Kg=0.6780, Kb=0.0593
		if (m_colorRange == COLOR_RANGE_FULL) {
			cr = 378;  cgv = -146; cgu = -42;  cb = 482;
		} else {
			cr = 431;  cgv = -167; cgu = -48;  cb = 551;
		}
		break;
	default: // COLOR_MATRIX_BT601
		// BT.601: Kr=0.299, Kg=0.587, Kb=0.114
		if (m_colorRange == COLOR_RANGE_FULL) {
			cr = 359;  cgv = -183; cgu = -88;  cb = 454;
		} else {
			cr = 409;  cgv = -208; cgu = -100; cb = 516;
		}
		break;
	}

	// Build LUTs: precompute coeff * (value - offset)
	// Y LUT: cy * (Y - y_offset)  for Y = 0..255
	for (i = 0; i < 256; i++) {
		int yv = i - y_offset;
		m_lut_cy[i] = cy * yv;
	}

	// Chroma LUTs: for U/V = 0..255, compute coeff * (value - 128)
	for (i = 0; i < 256; i++) {
		int uv = i - 128;
		m_lut_cr[i]  = cr * uv;
		m_lut_cb[i]  = cb * uv;
		m_lut_cgv[i] = cgv * uv;
		m_lut_cgu[i] = cgu * uv;
	}
}

#define clip(var) ((var>=255)?255:(var<=0)?0:var)

// Helper to read 16-bit LE/BE value
static inline int read16le(const unsigned char* p) { return p[0] | (p[1] << 8); }
static inline int read16be(const unsigned char* p) { return (p[0] << 8) | p[1]; }
static inline int read16(const unsigned char* p, int bigEndian)
{
	return bigEndian ? read16be(p) : read16le(p);
}

// The LUTs have 256 entries; shifted (10/12/16-bit) samples can exceed that,
// so clamp before indexing to avoid an out-of-bounds read.
static inline int to_lut_index(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }

// ========== yuv2rgb with LUT and range/matrix support ==========
void CyuvplayerDlg::yuv2rgb(void)
{
	// Allocation failed earlier (all buffers are all-or-nothing): rendering is
	// a no-op instead of dereferencing NULL. Keeps every caller safe.
	if (rgba == NULL || y == NULL || u == NULL || v == NULL || misc == NULL)
		return;

	int j, i;
	int stride_uv;
	int Y, U, V;

	unsigned char* line;
	unsigned char* cur;
	unsigned short* rgb16;
	const unsigned char* src;

	int h = height;
	int line_step;

	line = rgba;
	line_step = t_width << 2;

	// ========== Packed YUV444 (Y U V Y U V ...) ==========
	if (m_color == PACKED_YUV444) {
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				Y = misc[((__int64)j * width + i) * 3];
				U = misc[((__int64)j * width + i) * 3 + 1];
				V = misc[((__int64)j * width + i) * 3 + 2];
				*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
				cur++;
			}
			line += line_step;
		}
	}
	// ========== Planar YUV444 ==========
	else if (m_color == YUV444) {
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				Y = y[(__int64)j * width + i];
				U = u[(__int64)j * width + i];
				V = v[(__int64)j * width + i];
				*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
				cur++;
			}
			line += line_step;
		}
	}
	// ========== Planar YUV422 ==========
	else if (m_color == YUV422) {
		stride_uv = (width + 1) >> 1;
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				Y = y[(__int64)j * width + i];
				U = u[(__int64)j * stride_uv + (i >> 1)];
				V = v[(__int64)j * stride_uv + (i >> 1)];
				*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
				cur++;
			}
			line += line_step;
		}
	}
	// ========== Planar YUV420 + YV12 + Semi-planar NV12/NV21/NV16/NV61/NV24/NV42 ==========
	else if (m_color == YUV420 || m_color == YV12 || m_color == NV12 || m_color == NV21
		  || m_color == NV16 || m_color == NV61 || m_color == NV24 || m_color == NV42) {
		stride_uv = (width + 1) >> 1;
		const __int64 uv_stride = (__int64)2 * stride_uv;   // NV* interleaved UV row bytes
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				Y = y[(__int64)j * width + i];
				if (m_color == YUV420) {
					U = u[(j >> 1) * stride_uv + (i >> 1)];
					V = v[(j >> 1) * stride_uv + (i >> 1)];
				}
				else if (m_color == YV12) {
					V = v[(j >> 1) * stride_uv + (i >> 1)];
					U = u[(j >> 1) * stride_uv + (i >> 1)];
				}
				else if (m_color == NV12) {
					// 420 semi-planar: UV row stride = 2*ceil(width/2) (odd widths are padded)
					U = misc[(j >> 1) * uv_stride + ((i >> 1) << 1)];
					V = misc[(j >> 1) * uv_stride + ((i >> 1) << 1) + 1];
				}
				else if (m_color == NV21) {
					V = misc[(j >> 1) * uv_stride + ((i >> 1) << 1)];
					U = misc[(j >> 1) * uv_stride + ((i >> 1) << 1) + 1];
				}
				else if (m_color == NV16) {
					// 422 semi-planar: one UV row per Y row, same padded stride
					U = misc[(__int64)j * uv_stride + ((i >> 1) << 1)];
					V = misc[(__int64)j * uv_stride + ((i >> 1) << 1) + 1];
				}
				else if (m_color == NV61) {
					V = misc[(__int64)j * uv_stride + ((i >> 1) << 1)];
					U = misc[(__int64)j * uv_stride + ((i >> 1) << 1) + 1];
				}
				else if (m_color == NV24) {
					// 444 semi-planar: UV row stride = 2*width
					U = misc[(__int64)j * (width << 1) + (i << 1)];
					V = misc[(__int64)j * (width << 1) + (i << 1) + 1];
				}
				else { // NV42
					V = misc[(__int64)j * (width << 1) + (i << 1)];
					U = misc[(__int64)j * (width << 1) + (i << 1) + 1];
				}
				*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
				cur++;
			}
			line += line_step;
		}
	}
	// ========== Packed YUV422: UYVY ==========
	else if (m_color == UYVY) {
		// Row stride in misc is ceil(width/2)*4: reset src per row so odd
		// widths keep gathering from the row's own data (see LoadPacked422).
		const __int64 row_bytes = (__int64)((width+1)/2)*4;
		for (j = 0; j < h; j++) {
			cur = line;
			src = misc + (__int64)j*row_bytes;
			for (i = 0; i < width; i += 2) {
				U = src[0];  Y = src[1];  V = src[2];
				*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
				cur++;
				if (i + 1 < width) {
					Y = src[3];
					*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
					*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
					*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
					cur++;
				}
				src += 4;
			}
			line += line_step;
		}
	}
	// ========== Packed YUV422: YUYV ==========
	else if (m_color == YUYV) {
		const __int64 row_bytes = (__int64)((width+1)/2)*4;
		for (j = 0; j < h; j++) {
			cur = line;
			src = misc + (__int64)j*row_bytes;
			for (i = 0; i < width; i += 2) {
				Y = src[0];  U = src[1];  V = src[3];
				*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
				cur++;
				if (i + 1 < width) {
					Y = src[2];
					*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
					*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
					*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
					cur++;
				}
				src += 4;
			}
			line += line_step;
		}
	}
	// ========== Packed YUV422: YVYU ==========
	else if (m_color == YVYU) {
		const __int64 row_bytes = (__int64)((width+1)/2)*4;
		for (j = 0; j < h; j++) {
			cur = line;
			src = misc + (__int64)j*row_bytes;
			for (i = 0; i < width; i += 2) {
				Y = src[0];  V = src[1];  U = src[3];
				*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
				cur++;
				if (i + 1 < width) {
					Y = src[2];
					*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
					*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
					*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
					cur++;
				}
				src += 4;
			}
			line += line_step;
		}
	}
	// ========== Packed YUV422: VYUY ==========
	else if (m_color == VYUY) {
		const __int64 row_bytes = (__int64)((width+1)/2)*4;
		for (j = 0; j < h; j++) {
			cur = line;
			src = misc + (__int64)j*row_bytes;
			for (i = 0; i < width; i += 2) {
				V = src[0];  Y = src[1];  U = src[2];
				*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
				cur++;
				if (i + 1 < width) {
					Y = src[3];
					*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
					*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
					*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
					cur++;
				}
				src += 4;
			}
			line += line_step;
		}
	}
	// ========== P010: 10-bit 4:2:0 semi-planar, little-endian/MSB-aligned ==========
	else if (m_color == P010) {
		const __int64 uv_row_bytes = (__int64)((width + 1) >> 1) * 4;
		for (j = 0; j < h; j++) {
			cur = line;
			const __int64 y_row_bytes = (__int64)j * width * 2;
			const __int64 uv_row_offset = (__int64)(j >> 1) * uv_row_bytes;
			for (i = 0; i < width; i++) {
				const __int64 y_offset = y_row_bytes + (__int64)i * 2;
				const __int64 uv_offset = uv_row_offset + (__int64)(i >> 1) * 4;
				// MSB-aligned: >> 8 brings the 10-bit sample into 8-bit range.
				Y = to_lut_index(read16le(y + y_offset) >> 8);
				U = to_lut_index(read16le(misc + uv_offset) >> 8);
				V = to_lut_index(read16le(misc + uv_offset + 2) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
				cur++;
			}
			line += line_step;
		}
	}
	// ========== YUV420 10-bit LE/BE ==========
	else if (m_color == YUV420_10LE || m_color == YUV420_10BE) {
		int isBE = (m_color == YUV420_10BE);
		// 16-bit chroma samples: row stride is 2*ceil(width/2) bytes (odd widths padded)
		const __int64 uv_row = (__int64)2 * ((width + 1) >> 1);
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				Y = to_lut_index(read16(&y[((__int64)j * width + i) * 2], isBE) >> 2); // 10-bit → 8-bit
				U = to_lut_index(read16(&u[(j >> 1) * uv_row + (i >> 1) * 2], isBE) >> 2);
				V = to_lut_index(read16(&v[(j >> 1) * uv_row + (i >> 1) * 2], isBE) >> 2);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
				cur++;
			}
			line += line_step;
		}
	}
	// ========== YUV444 10-bit LE/BE ==========
	else if (m_color == YUV444_10LE || m_color == YUV444_10BE) {
		int isBE = (m_color == YUV444_10BE);
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				Y = to_lut_index(read16(&y[((__int64)j * width + i) * 2], isBE) >> 2);
				U = to_lut_index(read16(&u[((__int64)j * width + i) * 2], isBE) >> 2);
				V = to_lut_index(read16(&v[((__int64)j * width + i) * 2], isBE) >> 2);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
				cur++;
			}
			line += line_step;
		}
	}
	// ========== YUV420 12/16-bit LE/BE ==========
	else if (m_color == YUV420_12LE || m_color == YUV420_12BE
		  || m_color == YUV420_16LE || m_color == YUV420_16BE) {
		int isBE = (m_color == YUV420_12BE || m_color == YUV420_16BE);
		int shift = (m_color == YUV420_12LE || m_color == YUV420_12BE) ? 4 : 8;
		const __int64 uv_row = (__int64)2 * ((width + 1) >> 1);   // see YUV420_10 above
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				Y = to_lut_index(read16(&y[((__int64)j * width + i) * 2], isBE) >> shift);
				U = to_lut_index(read16(&u[(j >> 1) * uv_row + (i >> 1) * 2], isBE) >> shift);
				V = to_lut_index(read16(&v[(j >> 1) * uv_row + (i >> 1) * 2], isBE) >> shift);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cr[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cgu[U] + m_lut_cgv[V] + 128) >> 8);
				*cur++ = clip((m_lut_cy[Y] + m_lut_cb[U] + 128) >> 8);
				cur++;
			}
			line += line_step;
		}
	}
	// ========== RGB24 (true RGB) ==========
	else if (m_color == RGB24) {
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				*cur++ = misc[((__int64)j * width + i) * 3 + 0];
				*cur++ = misc[((__int64)j * width + i) * 3 + 1];
				*cur++ = misc[((__int64)j * width + i) * 3 + 2];
				cur++;
			}
			line += line_step;
		}
	}
	// ========== RGB32 (true RGBA) ==========
	else if (m_color == RGB32) {
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				*cur++ = misc[((__int64)j * width + i) * 4 + 0];
				*cur++ = misc[((__int64)j * width + i) * 4 + 1];
				*cur++ = misc[((__int64)j * width + i) * 4 + 2];
				cur++;
			}
			line += line_step;
		}
	}
	// ========== RGB16 (RGB565) ==========
	else if (m_color == RGB16) {
		rgb16 = (unsigned short*)misc;
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				unsigned short p = rgb16[(__int64)j * width + i];
				*cur++ = ((p >> 11) & 0x1F) << 3;
				*cur++ = ((p >> 5) & 0x3F) << 2;
				*cur++ = (p & 0x1F) << 3;
				cur++;
			}
			line += line_step;
		}
	}
	// ========== RGB555 (XRGB1555: bit15 unused, R=14-10, G=9-5, B=4-0) ==========
	else if (m_color == RGB555) {
		rgb16 = (unsigned short*)misc;
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				unsigned short p = rgb16[(__int64)j * width + i];
				*cur++ = ((p >> 10) & 0x1F) << 3;
				*cur++ = ((p >> 5) & 0x1F) << 3;
				*cur++ = (p & 0x1F) << 3;
				cur++;
			}
			line += line_step;
		}
	}
	// ========== RGBA5551 (R=15-11, G=10-6, B=5-1, A=0) ==========
	else if (m_color == RGBA5551) {
		rgb16 = (unsigned short*)misc;
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				unsigned short p = rgb16[(__int64)j * width + i];
				*cur++ = ((p >> 11) & 0x1F) << 3;
				*cur++ = ((p >> 6) & 0x1F) << 3;
				*cur++ = ((p >> 1) & 0x1F) << 3;
				cur++;
			}
			line += line_step;
		}
	}
	// ========== BGR24 ==========
	else if (m_color == BGR24) {
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				*cur++ = misc[((__int64)j * width + i) * 3 + 2];
				*cur++ = misc[((__int64)j * width + i) * 3 + 1];
				*cur++ = misc[((__int64)j * width + i) * 3 + 0];
				cur++;
			}
			line += line_step;
		}
	}
	// ========== BGR32 ==========
	else if (m_color == BGR32) {
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				*cur++ = misc[((__int64)j * width + i) * 4 + 2];
				*cur++ = misc[((__int64)j * width + i) * 4 + 1];
				*cur++ = misc[((__int64)j * width + i) * 4 + 0];
				cur++;
			}
			line += line_step;
		}
	}
	// ========== BGR16 ==========
	else if (m_color == BGR16) {
		rgb16 = (unsigned short*)misc;
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				unsigned short p = rgb16[(__int64)j * width + i];
				*cur++ = (p & 0x1F) << 3;
				*cur++ = ((p >> 5) & 0x3F) << 2;
				*cur++ = ((p >> 11) & 0x1F) << 3;
				cur++;
			}
			line += line_step;
		}
	}
	// ========== BGR555 (bit15 unused, B=14-10, G=9-5, R=4-0) ==========
	else if (m_color == BGR555) {
		rgb16 = (unsigned short*)misc;
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				unsigned short p = rgb16[(__int64)j * width + i];
				*cur++ = (p & 0x1F) << 3;
				*cur++ = ((p >> 5) & 0x1F) << 3;
				*cur++ = ((p >> 10) & 0x1F) << 3;
				cur++;
			}
			line += line_step;
		}
	}
	// ========== RGB48 ==========
	else if (m_color == RGB48) {
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				__int64 offset = ((__int64)j * width + i) * 6;
				*cur++ = misc[offset + 1];
				*cur++ = misc[offset + 3];
				*cur++ = misc[offset + 5];
				cur++;
			}
			line += line_step;
		}
	}
	// ========== RGBA64 ==========
	else if (m_color == RGBA64) {
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				__int64 offset = ((__int64)j * width + i) * 8;
				*cur++ = misc[offset + 1];
				*cur++ = misc[offset + 3];
				*cur++ = misc[offset + 5];
				cur++;
			}
			line += line_step;
		}
	}
	// ========== GRAY16 ==========
	else if (m_color == GRAY16) {
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				unsigned char g8 = y[((__int64)j * width + i) * 2 + 1];
				*cur++ = g8; *cur++ = g8; *cur++ = g8; cur++;
			}
			line += line_step;
		}
	}
	// ========== YYY (8-bit grayscale) ==========
	else {
		for (j = 0; j < h; j++) {
			cur = line;
			for (i = 0; i < width; i++) {
				unsigned char g8 = y[(__int64)j * width + i];
				*cur++ = g8; *cur++ = g8; *cur++ = g8; cur++;
			}
			line += line_step;
		}
	}
}

// ========== Old OnColor (unchanged) ==========
void CyuvplayerDlg::OnColor(UINT nID )
{

	// TODO: Add your command handler code here
	int i;

	// uncheck all size menu items
	for (i = ID_COLOR_START ; i <= ID_COLOR_END ; i++)
			menu->CheckMenuItem(i,	MF_UNCHECKED);

	switch( nID ){
		// Planar YUV formats
		case ID_COLOR_YUV444:
			menu->CheckMenuItem( ID_COLOR_YUV444, MF_CHECKED);
			m_color = YUV444;
			break;

		case ID_COLOR_YUV422:
			menu->CheckMenuItem( ID_COLOR_YUV422, MF_CHECKED);
			m_color = YUV422;
			break;

		case ID_COLOR_YUV420:
			menu->CheckMenuItem( ID_COLOR_YUV420, MF_CHECKED);
			m_color = YUV420;
			break;

		case ID_COLOR_YV12:
			menu->CheckMenuItem( ID_COLOR_YV12, MF_CHECKED);
			m_color = YV12;
			break;

		// Packed YUV formats
		case ID_COLOR_PACKEDYUV444:
			menu->CheckMenuItem( ID_COLOR_PACKEDYUV444, MF_CHECKED);
			m_color = PACKED_YUV444;
			break;

		case ID_COLOR_UYVY:
			menu->CheckMenuItem( ID_COLOR_UYVY, MF_CHECKED);
			m_color = UYVY;
			break;

		case ID_COLOR_YUYV:
			menu->CheckMenuItem( ID_COLOR_YUYV, MF_CHECKED);
			m_color = YUYV;
			break;

		case ID_COLOR_YVYU:
			menu->CheckMenuItem( ID_COLOR_YVYU, MF_CHECKED);
			m_color = YVYU;
			break;

		case ID_COLOR_VYUY:
			menu->CheckMenuItem( ID_COLOR_VYUY, MF_CHECKED);
			m_color = VYUY;
			break;

		case ID_COLOR_NV12:
			menu->CheckMenuItem( ID_COLOR_NV12, MF_CHECKED);
			m_color = NV12;
			break;

		case ID_COLOR_NV21:
			menu->CheckMenuItem( ID_COLOR_NV21, MF_CHECKED);
			m_color = NV21;
			break;

		case ID_COLOR_NV16:
			menu->CheckMenuItem( ID_COLOR_NV16, MF_CHECKED);
			m_color = NV16;
			break;

		case ID_COLOR_NV61:
			menu->CheckMenuItem( ID_COLOR_NV61, MF_CHECKED);
			m_color = NV61;
			break;

		case ID_COLOR_NV24:
			menu->CheckMenuItem( ID_COLOR_NV24, MF_CHECKED);
			m_color = NV24;
			break;

		case ID_COLOR_NV42:
			menu->CheckMenuItem( ID_COLOR_NV42, MF_CHECKED);
			m_color = NV42;
			break;

		case ID_COLOR_P010:
			menu->CheckMenuItem(ID_COLOR_P010, MF_CHECKED);
			m_color = P010;
			break;

		// 10-bit YUV formats
		case ID_COLOR_YUV420_10LE:
			menu->CheckMenuItem( ID_COLOR_YUV420_10LE, MF_CHECKED);
			m_color = YUV420_10LE;
			break;

		case ID_COLOR_YUV420_10BE:
			menu->CheckMenuItem( ID_COLOR_YUV420_10BE, MF_CHECKED);
			m_color = YUV420_10BE;
			break;

		case ID_COLOR_YUV444_10LE:
			menu->CheckMenuItem( ID_COLOR_YUV444_10LE, MF_CHECKED);
			m_color = YUV444_10LE;
			break;

		case ID_COLOR_YUV444_10BE:
			menu->CheckMenuItem( ID_COLOR_YUV444_10BE, MF_CHECKED);
			m_color = YUV444_10BE;
			break;

		// 12-bit YUV formats
		case ID_COLOR_YUV420_12LE:
			menu->CheckMenuItem( ID_COLOR_YUV420_12LE, MF_CHECKED);
			m_color = YUV420_12LE;
			break;

		case ID_COLOR_YUV420_12BE:
			menu->CheckMenuItem( ID_COLOR_YUV420_12BE, MF_CHECKED);
			m_color = YUV420_12BE;
			break;

		// 16-bit YUV formats
		case ID_COLOR_YUV420_16LE:
			menu->CheckMenuItem( ID_COLOR_YUV420_16LE, MF_CHECKED);
			m_color = YUV420_16LE;
			break;

		case ID_COLOR_YUV420_16BE:
			menu->CheckMenuItem( ID_COLOR_YUV420_16BE, MF_CHECKED);
			m_color = YUV420_16BE;
			break;

		// RGB formats (true RGB order: R at byte 0)
		case ID_COLOR_RGB24:
			menu->CheckMenuItem( ID_COLOR_RGB24, MF_CHECKED);
			m_color = RGB24;
			break;

		case ID_COLOR_RGB32:
			menu->CheckMenuItem( ID_COLOR_RGB32, MF_CHECKED);
			m_color = RGB32;
			break;

		case ID_COLOR_RGB16:
			menu->CheckMenuItem( ID_COLOR_RGB16, MF_CHECKED);
			m_color = RGB16;
			break;

		case ID_COLOR_RGB555:
			menu->CheckMenuItem( ID_COLOR_RGB555, MF_CHECKED);
			m_color = RGB555;
			break;

		case ID_COLOR_RGBA5551:
			menu->CheckMenuItem( ID_COLOR_RGBA5551, MF_CHECKED);
			m_color = RGBA5551;
			break;

		// BGR formats (B at byte 0, same as old "RGB" behavior)
		case ID_COLOR_BGR24:
			menu->CheckMenuItem( ID_COLOR_BGR24, MF_CHECKED);
			m_color = BGR24;
			break;

		case ID_COLOR_BGR32:
			menu->CheckMenuItem( ID_COLOR_BGR32, MF_CHECKED);
			m_color = BGR32;
			break;

		case ID_COLOR_BGR16:
			menu->CheckMenuItem( ID_COLOR_BGR16, MF_CHECKED);
			m_color = BGR16;
			break;

		case ID_COLOR_BGR555:
			menu->CheckMenuItem( ID_COLOR_BGR555, MF_CHECKED);
			m_color = BGR555;
			break;

		// High bit-depth RGB
		case ID_COLOR_RGB48:
			menu->CheckMenuItem( ID_COLOR_RGB48, MF_CHECKED);
			m_color = RGB48;
			break;

		case ID_COLOR_RGBA64:
			menu->CheckMenuItem( ID_COLOR_RGBA64, MF_CHECKED);
			m_color = RGBA64;
			break;

		// Grayscale
		case ID_COLOR_GRAY16:
			menu->CheckMenuItem( ID_COLOR_GRAY16, MF_CHECKED);
			m_color = GRAY16;
			break;

		// grey (default)
		default:
			menu->CheckMenuItem( ID_COLOR_Y, MF_CHECKED);
			m_color = YYY;
			
	}
	AllocBuffers();
	UpdateParameter();
	LoadFrame();

}

// Compute frame_size_y / frame_size_uv / frame_size for the current geometry
// and color format. Has no file dependency, safe to call at any time.
void CyuvplayerDlg::ComputeFrameSizes(void)
{
	frame_size_y = (__int64)width*height;

	// UV stride and size based on chroma subsampling
	if (m_color == YUV444 || m_color == PACKED_YUV444 || m_color == YUV444_10LE || m_color == YUV444_10BE
		|| m_color == NV24 || m_color == NV42)
		frame_size_uv = (__int64)width*height;
	else if (m_color == YUV422 || m_color == NV16 || m_color == NV61)
		frame_size_uv = (__int64)((width+1)>>1)*height;
	else if (m_color == YUV420 || m_color == YV12 || m_color == NV12 || m_color == NV21 || m_color == P010
			|| m_color == YUV420_10LE || m_color == YUV420_10BE
			|| m_color == YUV420_12LE || m_color == YUV420_12BE
			|| m_color == YUV420_16LE || m_color == YUV420_16BE)
		frame_size_uv = (__int64)((width+1)>>1) * ((height+1)>>1);
	else 
		frame_size_uv = 0;

	// Adjust for bit depth (10/12/16-bit formats use 2 bytes per sample)
	if (m_color == P010
		|| m_color == YUV420_10LE || m_color == YUV420_10BE
		|| m_color == YUV444_10LE || m_color == YUV444_10BE
		|| m_color == YUV420_12LE || m_color == YUV420_12BE
		|| m_color == YUV420_16LE || m_color == YUV420_16BE
		|| m_color == GRAY16)
	{
		frame_size_y  *= 2;
		frame_size_uv *= 2;
	}

	// Frame size in bytes. Keep every multiplication in 64-bit so large
	// sizes (up to 32768) cannot overflow like the old int math did.
	if (m_color == RGB32 || m_color == BGR32)
		frame_size = frame_size_y*4;
	else if (m_color == RGB24 || m_color == BGR24)
		frame_size = frame_size_y*3;
	else if (m_color == RGB16 || m_color == BGR16 || m_color == RGB555 || m_color == BGR555 || m_color == RGBA5551)
		frame_size = frame_size_y*2;
	else if (m_color == RGB48)
		frame_size = frame_size_y*6;   // 3 channels * 2 bytes
	else if (m_color == RGBA64)
		frame_size = frame_size_y*8;   // 4 channels * 2 bytes
	else if (m_color == UYVY || m_color == YUYV || m_color == YVYU || m_color == VYUY)
		// Packed 4:2:2: each row is ceil(width/2) 4-byte macropixels, matching
		// LoadPacked422() and yuv2rgb(). Odd widths are padded, so this is not
		// 2*width*height.
		frame_size = (__int64)((width+1)>>1)*4*height;
	else 
		frame_size = frame_size_y + 2*frame_size_uv;
}

// Show why an allocation was refused / failed.
void CyuvplayerDlg::report_alloc_error(bool tex_overflow)
{
	wchar_t msg[512];
	if (tex_overflow)
		wsprintf(msg,
			L"Allocation for this size exceeds the 32-bit process limit (4 GB).\n\n"
			L"Reduce the image size (Size -> Custom).");
	else
		wsprintf(msg,
			L"Out of memory allocating frame buffers.\n\n"
			L"Reduce the image size (Size -> Custom) or free some memory.");
	AfxMessageBox(msg, MB_OK | MB_ICONERROR);
}

// (Re)allocate frame buffers with exact sizes for the current geometry & format.
// Keeps memory usage minimal (important for 32-bit builds and wide images
// such as 16384x1548, where oversized buffers cause "out of memory").
// All-or-nothing: buffers are committed only when every allocation succeeds,
// otherwise all pointers end up NULL (LoadFrame() checks this).
bool CyuvplayerDlg::AllocBuffers(void)
{
	// Release old buffers
	if( y != NULL ) { delete[] y; y = NULL; }
	if( u != NULL ) { delete[] u; u = NULL; }
	if( v != NULL ) { delete[] v; v = NULL; }
	// The view caches a raw pointer to rgba for mouse-over pixel inspection;
	// drop it first, or OnMouseMove() reads freed memory until the next frame
	// is rendered (and forever if this allocation fails).
	if( OpenGLView != NULL ) OpenGLView->InvalidateImage();
	if( rgba != NULL ) { delete[] rgba; rgba = NULL; }
	if( segment != NULL ) { delete[] segment; segment = NULL; }
	if( misc != NULL ) { delete[] misc; misc = NULL; }

	ComputeFrameSizes();

	// Y plane: exactly the size LoadFrame() reads for this format
	__int64 y_size = frame_size_y;
	if( y_size < 1 ) y_size = 1;

	// U/V planes: cover both the loaded chroma data and the RGB->YUV
	// export path, which writes up to width*height samples per plane
	__int64 uv_size = frame_size_uv;
	if( uv_size < (__int64)width*height ) uv_size = (__int64)width*height;
	if( uv_size < 1 ) uv_size = 1;

	// Guard against 32-bit size_t truncation: on Win32 builds size_t is
	// 32 bits, so casting anything above 4 GB-1 to size_t silently yields
	// a small (often zero) size and the following writes corrupt the heap.
	// Fail cleanly instead. Win64 builds have no such limit here.
#ifdef _WIN64
	const __int64 ALLOC_MAX = (__int64)0x7FFFFFFFFFFFFFFF;
#else
	const __int64 ALLOC_MAX = (__int64)0xFFFFFFFF;
#endif
	if (y_size > ALLOC_MAX || uv_size > ALLOC_MAX
		|| (__int64)t_width*t_height*4 > ALLOC_MAX)
	{
		report_alloc_error(true);
		return false;
	}

	// misc buffer: exact max bytes LoadFrame()/yuv2rgb() touch for this format.
	// Use 64-bit math so large sizes (up to 32768x32768) do not overflow int.
	__int64 misc_size;
	if (m_color == RGB32 || m_color == BGR32)
		misc_size = (__int64)width*height*4;
	else if (m_color == RGB24 || m_color == BGR24 || m_color == PACKED_YUV444)
		misc_size = (__int64)width*height*3;
	else if (m_color == RGB16 || m_color == BGR16 || m_color == RGB555 || m_color == BGR555 || m_color == RGBA5551)
		misc_size = (__int64)width*height*2;
	else if (m_color == UYVY || m_color == YUYV || m_color == YVYU || m_color == VYUY)
		// Packed 4:2:2: yuv2rgb() walks ceil(width/2) pixel pairs per row and
		// reads 4 bytes each, so round the width up to avoid an out-of-bounds
		// read on odd widths (4 bytes per pixel pair).
		misc_size = (__int64)((width+1)/2)*4*height;
	else if (m_color == RGB48)
		misc_size = (__int64)width*height*6;
	else if (m_color == RGBA64)
		misc_size = (__int64)width*height*8;
	else if (m_color == NV12 || m_color == NV21 || m_color == NV16 || m_color == NV61 || m_color == P010
		  || m_color == NV24 || m_color == NV42)
		misc_size = (__int64)2*frame_size_uv;   // interleaved UV plane
	else
		misc_size = 1;                 // planar formats don't use misc

	if (misc_size > ALLOC_MAX)
	{
		report_alloc_error(true);
		return false;
	}

	// All-or-nothing allocation. MSVC "new" signals OOM both via
	// std::bad_alloc and (inside MFC builds) via CMemoryException*,
	// so catch both flavours.
	unsigned char* ny = NULL;
	unsigned char* nu = NULL;
	unsigned char* nv = NULL;
	unsigned char* nmisc = NULL;
	unsigned char* nrgba = NULL;
	unsigned char* nsegment = NULL;

	bool ok = true;
	try {
		ny      = new unsigned char[(size_t)y_size];
		nu      = new unsigned char[(size_t)uv_size];
		nv      = new unsigned char[(size_t)uv_size];
		nmisc   = new unsigned char[(size_t)misc_size];
		nrgba   = new unsigned char[(size_t)((__int64)t_width*t_height*4)];
		nsegment= new unsigned char[(size_t)((__int64)t_width*t_height*4)];
	}
	catch (std::bad_alloc&) { ok = false; }
	catch (CException* e)   { e->Delete(); ok = false; }
	catch (...)             { ok = false; }

	if (!ok)
	{
		// release the partial allocations, keep all member pointers NULL
		delete[] ny; delete[] nu; delete[] nv;
		delete[] nmisc; delete[] nrgba; delete[] nsegment;
		report_alloc_error(false);
		return false;
	}

	y       = ny;
	u       = nu;
	v       = nv;
	misc    = nmisc;
	rgba    = nrgba;
	segment = nsegment;

	// reset alpha value to 255
	memset( rgba, 255, (size_t)((__int64)t_width*t_height*4) );
	return true;
}

void CyuvplayerDlg::UpdateParameter()
{
	__int64 size;

	if( fd < 0 ){
		count = 0;
		return;
	}

	// Buffers were not (successfully) allocated, e.g. right after startup
	// or after an out-of-memory error: nothing sane to traverse yet.
	if( y == NULL ){
		count = 0;
		return;
	}

	_lseeki64( fd, 0, SEEK_END );
	size = _telli64(fd);

	ComputeFrameSizes();

	// frame_size is now __int64, so this division cannot div-by-zero on
	// int overflow anymore (it previously could produce 0 for huge mismatched
	// sizes). count stays int: the slider API is int-based and the frame
	// number display knows no billions-of-frames case in practice.
	if (frame_size > 0)
		count = (int)(size / frame_size);
	else
		count = 0;

	// Keep cur inside the range of the new frame count.
	if (count <= 0)
		cur = 0;
	else if (cur >= count)
		cur = count - 1;
	else if (cur < 0)
		cur = 0;

	m_slider.SetRange(0, count);
	m_slider.SetTicFreq(1);
}

void CyuvplayerDlg::LoadFrame(void)
{

	wchar_t buf[1024];
	wsprintf( buf, L"%s - frame: %d/%d", filename, cur+1, count );
	SetWindowText(buf);

	if( fd < 0 ){
		m_slider.SetPos(0);
		return;
	}

	_lseeki64( fd, (__int64)cur*frame_size, SEEK_SET );

	// Buffers not allocated (allocation failed earlier): nothing to read into.
	if( y == NULL || rgba == NULL )
		return;

	// RGB / BGR / high-bitdepth: read into misc buffer
	if( m_color == RGB32 || m_color == BGR32 )
		_read( fd, misc, clamp_read_count(frame_size_y*4) );
	else if( m_color == RGB24 || m_color == BGR24 )
		_read( fd, misc, clamp_read_count(frame_size_y*3) );
	else if( m_color == RGB16 || m_color == BGR16 || m_color == RGB555 || m_color == BGR555 || m_color == RGBA5551 )
		_read( fd, misc, clamp_read_count(frame_size_y*2) );
	else if( m_color == RGB48 )
		_read( fd, misc, clamp_read_count(frame_size_y*6) );
	else if( m_color == RGBA64 )
		_read( fd, misc, clamp_read_count(frame_size_y*8) );

	// Packed YUV: read into misc
	else if( m_color == PACKED_YUV444 )
		_read( fd, misc, clamp_read_count(frame_size) );
	else if( m_color == UYVY || m_color == YUYV || m_color == YVYU || m_color == VYUY )
		LoadPacked422();   // row by row: misc rows are stride-padded, see there

	// Semi-planar: Y into y, interleaved UV into misc
	else if( m_color == NV12 || m_color == NV21 || m_color == NV16 || m_color == NV61 || m_color == NV24 || m_color == NV42 || m_color == P010)
	{
		_read( fd, y,    clamp_read_count(frame_size_y) );
		_read( fd, misc, clamp_read_count(2*frame_size_uv) );
	}

	// Planar YUV / Grayscale: Y into y, U/V or nothing
	else if (m_color == YV12)
	{
		// YV12: Y plane, then V plane, then U plane
		_read( fd, y, clamp_read_count(frame_size_y) );
		_read( fd, v, clamp_read_count(frame_size_uv) );
		_read( fd, u, clamp_read_count(frame_size_uv) );
	}

	else
	{
		// Planar: Y, then U, then V (or just Y for grayscale)
		_read( fd, y, clamp_read_count(frame_size_y) );
		if (m_color != YYY && m_color != GRAY16) {
			_read( fd, u, clamp_read_count(frame_size_uv) );
			_read( fd, v, clamp_read_count(frame_size_uv) );
		}
	}

	yuv2rgb();
	OpenGLView->LoadTexture(rgba);

	m_slider.SetPos(cur);
	m_slider.UpdateData(FALSE);
}

// Packed 4:2:2 frames (UYVY/YUYV/YVYU/VYUY): read row by row into misc,
// where each row occupies ceil(width/2)*4 bytes. Reading width*height*2
// bytes in one go (the old code) desynchronised the rows on odd widths:
// the padded misc rows hold 2*height extra bytes, so the tail of the
// frame was read past one row image into the next. See LoadPacked422
// in yuv2rgb() for the matching per-row walk.
void CyuvplayerDlg::LoadPacked422(void)
{
	const __int64 row_bytes = (__int64)((width+1)/2)*4;
	const unsigned int bytes_per_row = clamp_read_count(row_bytes);

	for (int row = 0; row < height && misc != NULL; row++)
	{
		unsigned char* dst = misc + (__int64)row*row_bytes;
		if (_read(fd, dst, bytes_per_row) != (int)bytes_per_row)
			break;   // short file: leave the remaining rows at their old content
	}
}

// Export the luminance plane hidden in a packed 4:2:2 buffer (see
// LoadPacked422 above for the per-row stride). Each 4-byte macropixel holds
// two Y samples at byte offsets that depend on the layout:
//   UYVY / VYUY : Y at bytes 1 and 3 (Y is the second byte of each pair)
//   YUYV / YVYU : Y at bytes 0 and 2 (Y is the first byte of each pair)
// The caller passes y_in_second_byte accordingly; we peel width samples per
// row back out of misc into the y plane.
void CyuvplayerDlg::SavePacked422Raw(bool y_in_second_byte)
{
	const __int64 row_bytes = (__int64)((width + 1) / 2)*4;
	const int y_off_even = y_in_second_byte ? 1 : 0;   // Y of pixel 2k
	const int y_off_odd  = y_in_second_byte ? 3 : 2;   // Y of pixel 2k+1

	for (int row = 0; row < height; row++)
	{
		const unsigned char* src = misc + (__int64)row*row_bytes;
		unsigned char*       dst = y    + (__int64)row*width;

		for (int i = 0; i < width; i++)
		{
			const int pair = i / 2;
			dst[i] = src[4*pair + ((i % 2 == 0) ? y_off_even : y_off_odd)];
		}
	}

	// caller writes the y plane out
}



void CyuvplayerDlg::fforward(void)
{

	if( count <= 0 )
		cur = 0;
	else if( ++cur >= count )
		cur = count - 1;

	LoadFrame();
}

void CyuvplayerDlg::rewind(void)
{
	if( --cur < 0 )
		cur = 0;

	LoadFrame();
}

void CyuvplayerDlg::OnBnClickedRewind()
{
	// TODO: Add your control notification handler code here
	rewind();
}

void CyuvplayerDlg::OnBnClickedPlay()
{
	// TODO: Add your control notification handler code here
	if( cur >= (count-1) )
		cur = 0; //timer stop
	
	if( started ){
		StopTimer();
		started = FALSE;
	}
	else {
		StartTimer(); // timer start
		started = TRUE;
	}
}

void CyuvplayerDlg::OnBnClickedStop()
{
	// TODO: Add your control notification handler code here
	StopTimer();
	started = FALSE;

	cur = 0;
	LoadFrame();
}

void CyuvplayerDlg::OnBnClickedFforward()
{
	// TODO: Add your control notification handler code here
	fforward();
}

void CyuvplayerDlg::StartTimer(void)
{
	KillTimer(1);	
	SetTimer(1, (int)(1000.0/30), NULL);
}

void CyuvplayerDlg::StopTimer(void)
{
	KillTimer(1);
}

void CyuvplayerDlg::OnTimer(UINT_PTR nIDEvent)
{
	// TODO: Add your message handler code here and/or call default
	if( cur >= (count-1) ){
		started = FALSE;
		KillTimer(1);
	}
	else 
		fforward();

	CDialog::OnTimer(nIDEvent);
}

void CyuvplayerDlg::OnFileExit()
{
	// TODO: Add your command handler code here
	OnOK();
}

void CyuvplayerDlg::OnFramePrev()
{
	rewind();
}

void CyuvplayerDlg::OnFrameNext()
{
	fforward();
}

// ========== About dialog: version / git info / build date ==========
void CyuvplayerDlg::OnHelpAbout()
{
	CAboutDialog dlg(this);
	dlg.DoModal();
}

BOOL CyuvplayerDlg::PreTranslateMessage(MSG* pMsg) 
{
	// Mouse wheel over the image view: zoom around the cursor
	if (pMsg->message == WM_MOUSEWHEEL) {
		int delta = (int)(short)HIWORD(pMsg->wParam);
		CPoint screenPt((short)LOWORD(pMsg->lParam), (short)HIWORD(pMsg->lParam));
		CRect viewRect;
		OpenGLView->GetWindowRect(&viewRect);

		if (delta != 0 && viewRect.PtInRect(screenPt)) {
			float factor = (delta > 0) ? 1.25f : 0.8f;
			ApplyZoom(ratio * factor, FALSE, &screenPt);
			return TRUE;
		}
	}

	// Double-click on the image toggles between Fit and 1:1
	if (pMsg->message == WM_LBUTTONDBLCLK &&
		pMsg->hwnd == OpenGLView->GetSafeHwnd()) {
		if (m_fitToWindow)
			ApplyZoom(1.0f, FALSE);
		else
			ApplyZoom(1.0f, TRUE);
		return TRUE;
	}

	if(pMsg->message == WM_KEYDOWN){

		switch( pMsg->wParam ){
			case VK_LEFT:
				rewind();
				return TRUE;

			case VK_RIGHT:
				fforward();
				return TRUE;

			case VK_UP:
				ZoomStep(TRUE);
				return TRUE;

			case VK_DOWN:
				ZoomStep(FALSE);
				return TRUE;

			case VK_RETURN:
			case VK_ESCAPE:
				return TRUE;

			case VK_SPACE:
			case 'p':
			case 'P':
				OnBnClickedPlay();
				return TRUE;

			case 'o':
			case 'O':
				OnOpen();
				return TRUE;

			case 'd':
			case 'D':
				rewind();
				return TRUE;

			case 'f':
			case 'F':
				fforward();
				return TRUE;

			case 'g':
			case 'G':
				OnFileGo();
				return TRUE;

			case '0':
				ApplyZoom(1.0f, TRUE);
				return TRUE;

			case '1':
				ApplyZoom(1.0f, FALSE);
				return TRUE;

			case 'x':
			case 'X':
				OnOK();
				return TRUE;

		}

	}

	return CDialog::PreTranslateMessage(pMsg);
}
void CyuvplayerDlg::OnDestroy()
{
	CDialog::OnDestroy();

	// TODO: Add your message handler code here
	delete customDlg;

	if( y != NULL ) delete[] y;
	if( u != NULL ) delete[] u;
	if( v != NULL ) delete[] v;
	
	if( rgba != NULL ) delete[] rgba;
	if( segment != NULL ) delete[] segment;
	if( misc != NULL ) delete[] misc;

	if( fd > -1 ) _close(fd);
}

void CyuvplayerDlg::FileOpen( wchar_t* path )
{
	wchar_t* file;
	wchar_t* end;

#ifdef SUPPORT_PCRE
	pcre16* regex;

	wchar_t* pattern;
	int pattern_len;

	int pcre_vector[REGEX_BUF_SIZE];

	const char* err;
	int err_offset;

	int w, h;
	int rc;
#endif

	StopTimer();

	int newfd = -1;
	if( _wsopen_s( &newfd, path, O_RDONLY|O_BINARY, _SH_DENYNO, 0) != 0 ){
		wchar_t buf[MAX_PATH_LEN];
		_snwprintf_s( buf, _countof(buf), _TRUNCATE, L"Can't Open %s", path );
		MessageBox( buf );
		if( started )
			StartTimer();
		return;
	}

	if( fd > -1 )
		_close(fd);
	fd = newfd;
	UpdateFilename( path );

	started = FALSE;
	cur = 0;
	m_fitToWindow = TRUE;

	const filename_format_t* format = guess_filename_format(path);
	bool format_changed = format && format->color != m_color;
	if (format_changed)
		m_forceRealloc = TRUE;
	if (format) {
		m_color = format->color;
		for (int i = ID_COLOR_START; i <= ID_COLOR_END; ++i)
			menu->CheckMenuItem(i, MF_UNCHECKED);
		menu->CheckMenuItem(format->color_id, MF_CHECKED);
	}

	// get filename
	if ((file = wcsrchr(path, L'\\')) == NULL)
		file = path;
	else
		file = file++;
	
	// guess size
	wcstol(file, &end, 0);

#ifdef SUPPORT_PCRE
	int i, j;
	regex = pcre16_compile((PCRE_SPTR16)L"_(8k|4k|1440p|1080p|720p|wvga|wqvga|vga|qcif|cif|[1-9][0-9]*[x][1-9][0-9]*)_", PCRE_UTF16, &err, &err_offset, NULL);

	if (regex)
	{
		rc = pcre16_exec(regex, NULL, (PCRE_SPTR16)file, wcslen(file), 0, 0, pcre_vector, REGEX_BUF_SIZE);

		if (rc > 1)
		{
			pattern = file + pcre_vector[2 * 1 + 0];
			pattern_len = pcre_vector[2 * 1 + 1] - pcre_vector[2 * 1 + 0];

			for (i = 0; size_info[i].string != NULL; i++)
			{
				if (wcsncmp(pattern, size_info[i].string, pattern_len) == 0)
				{
					// uncheck all size menu items
					for (j = ID_SIZE_START; j <= ID_SIZE_END; j++)
						menu->CheckMenuItem(j, MF_UNCHECKED);

					// update SELECTED size
					menu->CheckMenuItem(size_info[i].size_id, MF_CHECKED);

					// reallocate memory
					Resize(size_info[i].width, size_info[i].height);

					break;
				}
			}

			if (size_info[i].string == NULL)
			{
				swscanf(pattern, L"%dx%d", &w, &h);

				// uncheck all size menu items
				for (j = ID_SIZE_START; j <= ID_SIZE_END; j++)
					menu->CheckMenuItem(j, MF_UNCHECKED);

				// update SELECTED size
				menu->CheckMenuItem(ID_SIZE_CUSTOM, MF_CHECKED);

				// reallocate memory
				Resize(w, h);
			}
		}

		pcre16_free(regex);
	}
#else
	// 1. 快速前置检查：如果不包含 'x'，则直接跳过匹配逻辑
	if (wcschr(file, L'x') != NULL || wcschr(file, L'X') != NULL)
	{
		bool matched = false;
		// 2. 首先尝试匹配预设列表 (如 "8k", "7680x4320" 等)
		for (int i = 0; size_info[i].string != NULL; i++)
		{
			if (wcsstr(file, size_info[i].string) != NULL)
			{
				// 匹配成功，执行 UI 更新和缩放
				this->_UpdateSizeUIAndResize(menu, size_info[i].width, size_info[i].height, size_info[i].size_id);
				matched = true;
				break;
			}
		}

		// 3. 如果预设列表没匹配到，尝试动态解析文件名中的 %dx%d
		if (!matched)
		{
			const wchar_t* currentPos = file;
			while ((currentPos = wcspbrk(currentPos, L"xX")) != NULL)
			{
				// 尝试从当前 'x' 位置往前找数字
				// 技巧：从 x 往前偏移一段距离，寻找符合数字x数字的结构
				// 比如 1440x1732，我们尝试从 x 前面的字符开始扫描
				const wchar_t* startSearch = currentPos;
				while (startSearch > file && iswdigit(*(startSearch - 1))) {
					startSearch--;
				}

				int w = 0, h = 0;
				if (this->_TryParseResolution(startSearch, w, h)) {
					if (w > 0 && h > 0) {
						this->_UpdateSizeUIAndResize(menu, w, h, 0);
						matched = true;
						break;
					}
				}
				currentPos++; // 如果这个 x 不行，找下一个 x
			}
		}
	}
#endif

	// Apply fit-to-window layout for the newly opened image
	Resize(width, height);

	UpdateParameter();
	LoadFrame();
}



void CyuvplayerDlg::_UpdateSizeUIAndResize(CMenu* menu, int w, int h, UINT size_id)
{
	// 取消所有已有勾选
	for (int j = ID_SIZE_START; j <= ID_SIZE_END; j++)
		menu->CheckMenuItem(j, MF_UNCHECKED);

	// 如果匹配的是预设 ID，则勾选对应菜单
	if (size_id >= ID_SIZE_START && size_id <= ID_SIZE_END) {
		menu->CheckMenuItem(size_id, MF_CHECKED);
	} else { // 非预设 ID, 更新 custom 的宽高
		customDlg->width = w;
		customDlg->height = h;
	}

	// 执行实际的重置大小函数
	Resize(w, h);
}


bool CyuvplayerDlg::_TryParseResolution(const wchar_t* text, int& w, int& h)
{
	if (!text) return false;

	const wchar_t* p = text;

	// 1. 解析 width
	int width = 0;
	int digits = 0;
	while (iswdigit(static_cast<wint_t>(*p)))
	{
		width = width * 10 + (*p - L'0');
		++p;
		++digits;

		// 防止异常超长数字
		if (digits > 6) return false;
	}

	if (digits == 0 || (*p != L'x' && *p != L'X'))
		return false;

	++p; // skip 'x'

	// 2. 解析 height
	int height = 0;
	digits = 0;
	while (iswdigit(static_cast<wint_t>(*p)))
	{
		height = height * 10 + (*p - L'0');
		++p;
		++digits;

		if (digits > 6) return false;
	}

	if (digits == 0)
		return false;

	// 3. 尾部必须是边界（字符串结束或分隔符）
	if (*p != L'\0' && iswdigit(static_cast<wint_t>(*p)))
		return false;

	if (width <= 0 || height <= 0)
		return false;

	if (width > 32768 || height > 32768)   // match the Size dialog limit
		return false;

	w = width;
	h = height;
	return true;
}


void CyuvplayerDlg::OnDropFiles(HDROP hDropInfo)
{
	// TODO: Add your message handler code here and/or call defaultTCHAR szFileName[_MAX_PATH];
	wchar_t szFileName[1024];

    ::DragQueryFile(hDropInfo, 0, szFileName, 1024);
	FileOpen( szFileName );

	CDialog::OnDropFiles(hDropInfo);
}


void CyuvplayerDlg::OnFileGo()
{
	// TODO: Add your command handler code here
	CGoDialog* GoDlg = new CGoDialog;

	GoDlg->frame_no = cur+1;
	GoDlg->DoModal();

	cur = GoDlg->frame_no-1;
	delete GoDlg;

	if( cur >= count )
		cur = count-1;
	else if( cur < 0 )
		cur = 0;

	LoadFrame();

}

void CyuvplayerDlg::OnContextMenu(CWnd* pWnd, CPoint point)
{
	// TODO: Add your message handler code here
	CMenu  ContextMenu;
	CMenu* PopUp;

	CRect  rect;

	ContextMenu.LoadMenu(IDR_CMENU);
	PopUp = ContextMenu.GetSubMenu(0);

	m_view.GetWindowRect(&rect);

	if( rect.PtInRect(point) )
		PopUp->TrackPopupMenu(TPM_LEFTALIGN| TPM_RIGHTBUTTON, point.x, point.y, this);

	else
		CDialog::OnContextMenu(pWnd,point);

}

void CyuvplayerDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
	// TODO: Add your message handler code here and/or call default

	cur = m_slider.GetPos();
	if( cur >= count )
		cur = count-1;

	LoadFrame();

	CDialog::OnHScroll(nSBCode, nPos, pScrollBar);
}

void CyuvplayerDlg::OnCmenuSaveLuminance()
{
	// TODO: Add your command handler code here
	wchar_t buf[MAX_PATH_LEN];
	int ofd;

	if( started )
		StopTimer();
	
	wsprintf( buf, L"%s_%d_y.raw", filename, cur );
	CFileDialog	dlg(
			TRUE, _T("RAW"), buf,
			OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT,
			_T("RAW Files (RAW)|*.RAW|")
			);

	if( IDOK != dlg.DoModal() )
		return;	
	
	CString cpath = dlg.GetPathName();
	wchar_t* path = cpath.GetBuffer(0);

	_wsopen_s( &ofd, path, O_WRONLY|O_BINARY|O_CREAT|O_TRUNC, _SH_DENYWR, _S_IREAD | _S_IWRITE );
	if( ofd < 0 ){

		wsprintf( buf, L"Can't Open %s for writing", path );
		MessageBox( buf );

	}
	else {

		// Packed 4:2:2 sources do not keep the luminance plane in y: peel
		// the Y samples back out of misc first (see SavePacked422Raw).
		if (m_color == UYVY || m_color == YUYV || m_color == YVYU || m_color == VYUY)
			SavePacked422Raw(m_color == UYVY || m_color == VYUY);

		_write( ofd, y, clamp_read_count(frame_size_y) );

		_close(ofd );

	}
	cpath.ReleaseBuffer();

	if( started )
		StartTimer();
	
}

void CyuvplayerDlg::OnCmenuSaveYuv( color_format type )
{
	// TODO: Add your command handler code here
	wchar_t buf[MAX_PATH_LEN];
	int ofd;

	if( started )
		StopTimer();
	
	if( type == YUV444 )
		wsprintf( buf, L"%s_%d_yuv444.yuv", filename, cur );
	else if( type == YUV422 )
		wsprintf( buf, L"%s_%d_yuv422.yuv", filename, cur );
	else
		wsprintf( buf, L"%s_%d_yuv420.yuv", filename, cur );

	CFileDialog	dlg(
			TRUE, _T("YUV"), buf,
			OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT,
			_T("YUV Files (YUV)|*.YUV|")
			);

	if( IDOK != dlg.DoModal() )
		return;	
	
	CString cpath = dlg.GetPathName();
	wchar_t* path = cpath.GetBuffer(0);

	_wsopen_s( &ofd, path, O_WRONLY|O_BINARY|O_CREAT|O_TRUNC, _SH_DENYWR, _S_IREAD | _S_IWRITE );
	if( ofd < 0 ){

		wsprintf( buf, L"Can't Open %s for writing", path );
		MessageBox( buf );

	}
	else {

		// if color format is not yuv444, make yuv444 from rgb
		if( m_color != type ){

			if( type == YUV444 )
				rgb2yuv444();
			else if( type == YUV422 )
				rgb2yuv422();
			else
				rgb2yuv420();

		}

		const __int64 luma_size = (__int64)width*height;
		const __int64 chroma_width = (width + 1) >> 1;
		__int64 chroma_size;
		if (type == YUV444)
			chroma_size = luma_size;
		else if (type == YUV422)
			chroma_size = chroma_width*height;
		else
			chroma_size = chroma_width*((height + 1) >> 1);

		_write(ofd, y, clamp_read_count(luma_size));
		_write(ofd, u, clamp_read_count(chroma_size));
		_write(ofd, v, clamp_read_count(chroma_size));
		_close(ofd );

	}
	cpath.ReleaseBuffer();

	if( started )
		StartTimer();
	

}

void CyuvplayerDlg::rgb2yuv444(){

	int j, i;
	int idx;

	int r, g, b;
	unsigned char* pos;
	unsigned char* line;
	
	line = rgba; idx = 0;
	for( j = 0 ; j < height ; j++ ){
		pos = line;
		for( i = 0 ; i < width ; i++ ){
			r = *pos; pos++;
			g = *pos; pos++;
			b = *pos; pos+=2;

			y[idx] = ((  66 * r + 129 * g +  25 * b + 128) >> 8) + 16;
			u[idx] = (( -38 * r -  74 * g + 112 * b + 128) >> 8) + 128;
			v[idx] = (( 112 * r -  94 * g -  18 * b + 128) >> 8) + 128;

			idx++;
		}
		line += t_width*4;
	}

}

void CyuvplayerDlg::rgb2yuv422(){
	const int chroma_width = (width + 1) >> 1;
	for (int j = 0; j < height; j++) {
		const unsigned char* row = rgba + (__int64)j*t_width*4;
		for (int i = 0; i < width; i++) {
			const unsigned char* pixel = row + i*4;
			const int r = pixel[0];
			const int g = pixel[1];
			const int b = pixel[2];
			const __int64 y_index = (__int64)j*width + i;

			y[y_index] = ((66*r + 129*g + 25*b + 128) >> 8) + 16;
		}

		for (int i = 0; i < width; i += 2) {
			int u_sum = 0;
			int v_sum = 0;
			int sample_count = 0;
			const int pair_end = (i + 2 < width) ? i + 2 : width;

			for (int x = i; x < pair_end; x++) {
				const unsigned char* pixel = row + x*4;
				const int r = pixel[0];
				const int g = pixel[1];
				const int b = pixel[2];
				u_sum += ((-38*r - 74*g + 112*b + 128) >> 8) + 128;
				v_sum += ((112*r - 94*g - 18*b + 128) >> 8) + 128;
				sample_count++;
			}

			const __int64 uv_index = (__int64)j*chroma_width + (i >> 1);
			u[uv_index] = u_sum / sample_count;
			v[uv_index] = v_sum / sample_count;
		}
	}
}

void CyuvplayerDlg::rgb2yuv420(){
	const int chroma_width = (width + 1) >> 1;
	const int chroma_height = (height + 1) >> 1;

	for (int j = 0; j < height; j++) {
		const unsigned char* row = rgba + (__int64)j*t_width*4;
		for (int i = 0; i < width; i++) {
			const unsigned char* pixel = row + i*4;
			const int r = pixel[0];
			const int g = pixel[1];
			const int b = pixel[2];
			const __int64 y_index = (__int64)j*width + i;

			y[y_index] = ((66*r + 129*g + 25*b + 128) >> 8) + 16;
		}
	}

	for (int j = 0; j < chroma_height; j++) {
		const int y_start = j*2;
		const int y_end = (y_start + 2 < height) ? y_start + 2 : height;
		for (int i = 0; i < chroma_width; i++) {
			const int x_start = i*2;
			const int x_end = (x_start + 2 < width) ? x_start + 2 : width;
			int u_sum = 0;
			int v_sum = 0;
			int sample_count = 0;

			for (int y_pos = y_start; y_pos < y_end; y_pos++) {
				const unsigned char* row = rgba + (__int64)y_pos*t_width*4;
				for (int x_pos = x_start; x_pos < x_end; x_pos++) {
					const unsigned char* pixel = row + x_pos*4;
					const int r = pixel[0];
					const int g = pixel[1];
					const int b = pixel[2];
					u_sum += ((-38*r - 74*g + 112*b + 128) >> 8) + 128;
					v_sum += ((112*r - 94*g - 18*b + 128) >> 8) + 128;
					sample_count++;
				}
			}

			const __int64 uv_index = (__int64)j*chroma_width + i;
			u[uv_index] = u_sum / sample_count;
			v[uv_index] = v_sum / sample_count;
		}
	}
}

void CyuvplayerDlg::OnCmenuSaveYuv444()
{
	OnCmenuSaveYuv(YUV444);
}

void CyuvplayerDlg::OnCmenuSaveYuv422()
{
	OnCmenuSaveYuv(YUV422);
}

void CyuvplayerDlg::OnCmenuSaveYuv420()
{
	OnCmenuSaveYuv(YUV420);
}

void CyuvplayerDlg::OnCmenuSaveRgb()
{
	// TODO: Add your command handler code here
	wchar_t buf[MAX_PATH_LEN];
	int ofd;

	int i, j, k;

	unsigned char* tmp;

	if( started )
		StopTimer();
	
	wsprintf( buf, L"%s_%d_rgb.bmp", filename, cur );
	CFileDialog	dlg(
			TRUE, _T("BMP"), buf,
			OFN_HIDEREADONLY|OFN_OVERWRITEPROMPT,
			_T("BMP Files (BMP)|*.BMP|")
			);

	if( IDOK != dlg.DoModal() )
		return;	
	
	CString cpath = dlg.GetPathName();
	wchar_t* path = cpath.GetBuffer(0);

	_wsopen_s( &ofd, path, O_WRONLY|O_BINARY|O_CREAT|O_TRUNC, _SH_DENYWR, _S_IREAD | _S_IWRITE );
	if( ofd < 0 ){
		wsprintf( buf, L"Can't Open %s for writing", path );
		MessageBox( buf );
	}
	else {
		BITMAPFILEHEADER fheader;
		BITMAPINFOHEADER header;

		memset( &fheader, 0, sizeof(BITMAPFILEHEADER) );
		fheader.bfType = 'B' | 'M'<<8;
		fheader.bfOffBits = sizeof(BITMAPFILEHEADER)+sizeof(BITMAPINFOHEADER);
		unsigned char* tmp = NULL;

		// The BMP export allocates its own buffer: apply the same 32-bit
		// limit as AllocBuffers() instead of risking a truncation to 0.
#ifdef _WIN64
		const __int64 BMP_ALLOC_MAX = (__int64)0x7FFFFFFFFFFFFFFF;
#else
		const __int64 BMP_ALLOC_MAX = (__int64)0xFFFFFFFF;
#endif
		const __int64 bmp_size = (__int64)width*height*4;
		if( bmp_size > BMP_ALLOC_MAX ){
			MessageBox( L"RGB export for this size exceeds the 32-bit process limit (4 GB)." );
			if( started )
				StartTimer();
			cpath.ReleaseBuffer();
			return;
		}

		fheader.bfSize = (DWORD)(fheader.bfOffBits + bmp_size);

		memset( &header, 0, sizeof(BITMAPINFOHEADER) );
		header.biSize = sizeof(BITMAPINFOHEADER);

		header.biWidth = width;
		header.biHeight = height;
		header.biPlanes = 1;
		header.biBitCount = 32;

		try {
			tmp = new unsigned char[(size_t)bmp_size];
		}
		catch (std::bad_alloc&) { tmp = NULL; }
		catch (CException* e)   { e->Delete(); tmp = NULL; }
		catch (...)             { tmp = NULL; }

		if( tmp == NULL ){
			MessageBox( L"Out of memory preparing the RGB export." );
			_close(ofd );
			if( started )
				StartTimer();
			cpath.ReleaseBuffer();
			return;
		}

		for( j = 0, k = height-1 ; j < height ; j++, k--){
			for( i = 0 ; i < width ; i++ ){
				__int64 dst = (__int64)(j*width+i)*4;
				__int64 src = (__int64)k*t_width*4 + (__int64)i*4;
				tmp[dst+2] = rgba[src];
				tmp[dst+1] = rgba[src+1];
				tmp[dst]   = rgba[src+2];
			}
		}

		_write( ofd, &fheader, sizeof(BITMAPFILEHEADER) );
		_write( ofd, &header, sizeof(BITMAPINFOHEADER) );
		_write( ofd, tmp, clamp_read_count(bmp_size) );

		_close(ofd );
		delete[] tmp;

	}
	cpath.ReleaseBuffer();

	if( started )
		StartTimer();
	
}

void CyuvplayerDlg::UpdateFilename(wchar_t* path)
{
	size_t len, start, end;

	len = wcslen(path);
	for( start = len-1 ; start >= 0 && path[start] != '\\' ; start-- ); start++;
	for( end = start+1 ; end < len && path[end] != '.' ; end++ );

	wcsncpy( filename, path+start, end-start );
	filename[end-start] = 0;
}

void CyuvplayerDlg::DrawSegment(void)
{
	int i, j, k;

	if (segment == NULL)
		return;

	// erase segment texture
	memset(segment, 0, (size_t)((__int64)t_width*t_height*4));

	if (segment_option & SEGMENT16x16)
	{
		for (j = 0 ; j < height ; j+= 16)
		{
			for (i = 0 ; i < width ; i+= 16)
			{
				for (k = 0 ; k < 16 ; k++)
				{
					if (j+15 < height && i+k < width)
					{
						// horizontal line
						segment[((__int64)(j+15)*t_width + (i+k))*4   ] = 0;
						segment[((__int64)(j+15)*t_width + (i+k))*4 +1] = 0;
						segment[((__int64)(j+15)*t_width + (i+k))*4 +2] = 255;
						segment[((__int64)(j+15)*t_width + (i+k))*4 +3] = 255;
					}
					
					if (j+k < height && i+15 < width)
					{
						// vertical line
						segment[((__int64)(j+k)*t_width + (i+15))*4   ] = 0;
						segment[((__int64)(j+k)*t_width + (i+15))*4 +1] = 0;
						segment[((__int64)(j+k)*t_width + (i+15))*4 +2] = 255;
						segment[((__int64)(j+k)*t_width + (i+15))*4 +3] = 255;
					}
				}
			}
		}
	}

	if (segment_option & SEGMENT32x32)
	{
		for (j = 0 ; j < height ; j+= 32)
		{
			for (i = 0 ; i < width ; i+= 32)
			{
				for (k = 0 ; k < 32 ; k++)
				{
					if (j+31 < height && i+k < width)
					{
						// horizontal line
						segment[((__int64)(j+31)*t_width + (i+k))*4   ] = 0;
						segment[((__int64)(j+31)*t_width + (i+k))*4 +1] = 255;
						segment[((__int64)(j+31)*t_width + (i+k))*4 +2] = 0;
						segment[((__int64)(j+31)*t_width + (i+k))*4 +3] = 255;
					}
					
					if (j+k < height && i+31 < width)
					{
						// vertical line
						segment[((__int64)(j+k)*t_width + (i+31))*4   ] = 0;
						segment[((__int64)(j+k)*t_width + (i+31))*4 +1] = 255;
						segment[((__int64)(j+k)*t_width + (i+31))*4 +2] = 0;
						segment[((__int64)(j+k)*t_width + (i+31))*4 +3] = 255;
					}
				}
			}
		}
	}

	if (segment_option & SEGMENT64x64)
	{
		for (j = 0 ; j < height ; j+= 64)
		{
			for (i = 0 ; i < width ; i+= 64)
			{
				for (k = 0 ; k < 64 ; k++)
				{
					if (j+63 < height && i+k < width)
					{
						// horizontal line
						segment[((__int64)(j+63)*t_width + (i+k))*4   ] = 255;
						segment[((__int64)(j+63)*t_width + (i+k))*4 +1] = 0;
						segment[((__int64)(j+63)*t_width + (i+k))*4 +2] = 0;
						segment[((__int64)(j+63)*t_width + (i+k))*4 +3] = 255;
					}
					
					if (j+k < height && i+63 < width)
					{
						// vertical line
						segment[((__int64)(j+k)*t_width + (i+63))*4   ] = 255;
						segment[((__int64)(j+k)*t_width + (i+63))*4 +1] = 0;
						segment[((__int64)(j+k)*t_width + (i+63))*4 +2] = 0;
						segment[((__int64)(j+k)*t_width + (i+63))*4 +3] = 255;
					}
				}
			}
		}
	}

	OpenGLView->LoadSegmentTexture(segment);
}
