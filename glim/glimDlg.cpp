
// glimDlg.cpp : implementation file
//

#include "pch.h"
#include "framework.h"
#include "glim.h"
#include "glimDlg.h"
#include "afxdialogex.h"
#include <cmath>
#include <ctime>
#include <cstdlib>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif // !M_PI

// CAboutDlg dialog used for App About

class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ABOUTBOX };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(IDD_ABOUTBOX)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()


// CglimDlg dialog



CglimDlg::CglimDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_GLIM_DIALOG, pParent)
	, m_nClickCount(0)
	, m_dCx(0), m_dCy(0), m_dRadius(0)
	, m_bCircleValid(false)
	, m_nDraggedPoint(-1)
	, m_nDotRadius(20) // 반지름 기본값 6px
	, m_nDotThickness(10) // 두께 기본값 2px
	, m_bThreadRunning(FALSE)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CglimDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CglimDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_WM_LBUTTONDOWN()
	ON_WM_MOUSEMOVE()
	ON_WM_LBUTTONUP()
	ON_BN_CLICKED(IDC_BTN_RESET, &CglimDlg::OnBnClickedBtnReset)
	ON_BN_CLICKED(IDC_BTN_RANDOM, &CglimDlg::OnBnClickedBtnRandom)
	ON_MESSAGE(WM_RANDOM_MOVE_STEP, &CglimDlg::OnRandomMoveStep)
END_MESSAGE_MAP()

// CglimDlg message handlers

BOOL CglimDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// Add "About..." menu item to system menu.

	// IDM_ABOUTBOX must be in the system command range.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		if (strAboutMenu.LoadString(IDS_ABOUTBOX)) {
			bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
			ASSERT(bNameValid);
		}
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here
	SetDlgItemInt(IDC_EDIT_DOT_RADIUS, m_nDotRadius);
	SetDlgItemInt(IDC_EDIT_DOT_THICKNESS, m_nDotThickness);

	UpdateCoordDisplay();

	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CglimDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialogEx::OnSysCommand(nID, lParam);
	}
}


// 원을 그릴 유효 영역 반환, 컨트롤 영역과 겹치지 않도록 분리, 다이얼 로그 클라이언트 영역에서 하단 120px를 컨트롤 영역으로 예약
CRect CglimDlg::GetDrawingRect()
{
	CRect rc;
	GetClientRect(&rc);
	rc.bottom -= 80;
	return rc;
}

bool CglimDlg::isInCircle(int x, int y, int nXCenter, int nYCenter, int nRadius)
{
	int dx = x - nXCenter;
	int dy = y - nYCenter;
	return (dx * dx + dy * dy) <= (nRadius * nRadius);
}

//세점을 지나는 외접원 중심(cx, cy)과 반지름을 계산
bool CglimDlg::CalcCircumscribedCircle(CPoint p1, CPoint p2, CPoint p3, double& cx, double& cy, double& radius)
{
	double x1 = p1.x, y1 = p1.y;
	double x2 = p2.x, y2 = p2.y;
	double x3 = p3.x, y3 = p3.y;

	// 분모 D 계산
	double D = 2.0 * (x1 * (y2 - y3) + x2 * (y3 - y1) + x3 * (y1 - y2));

	//D가 0에 가까우면 세 점이 일직선 -> 외접원 없음
	if (fabs(D) < 1e-6) {
		return false;
	}

	double sp1 = x1 * x1 + y1 * y1;
	double sp2 = x2 * x2 + y2 * y2;
	double sp3 = x3 * x3 + y3 * y3;

	// 외접원 중심 공식
	cx = (sp1 * (y2 - y3) + sp2 * (y3 - y1) + sp3 * (y1 - y2)) / D;
	cy = (sp1 * (x3 - x2) + sp2 * (x1 - x3) + sp3 * (x2 - x1)) / D;

	// 반지름 = 중심에서 임의의 한 점 까지 거리
	double dx = x1 - cx, dy = y1 - cy;
	radius = sqrt(dx * dx + dy * dy);

	return true;
}

void CglimDlg::drawCircle(unsigned char* fm, int stride, int fmW, int fmH, int cx, int cy, int nRadius, int penWidth, int nVal)
{
	if (nRadius < 1) return;

	int outerR = nRadius;
	int innerR = nRadius - penWidth;
	if (innerR < 0) innerR = 0;

	for (int py = cy - outerR; py <= cy + outerR; py++) {
		for (int px = cx - outerR; px <= cx + outerR; px++) {
			if (px < 0 || px >= fmW || py < 0 || py >= fmH) continue;

			int dx = px - cx;
			int dy = py - cy;
			int dist2 = dx * dx + dy * dy;

			// What: outer 이내이고 inner 바깥인 픽셀 = 원 테두리 링
			if (dist2 <= outerR * outerR && dist2 >= innerR * innerR) {
				int bufY = fmH - 1 - py;
				int idx = bufY * stride + px * 3;
				fm[idx + 0] = (unsigned char)nVal;
				fm[idx + 1] = (unsigned char)nVal;
				fm[idx + 2] = (unsigned char)nVal;
			}
		}
	}
}
void CglimDlg::drawFilledDot(unsigned char* fm, int stride, int fmW, int fmH, int cx, int cy, int nRadius, int nVal)
{
	for (int py = cy - nRadius; py <= cy + nRadius; py++) {
		for (int px = cx - nRadius; px <= cx + nRadius; px++) {
			if (px < 0 || px >= fmW || py < 0 || py >= fmH) continue;
			if (isInCircle(px, py, cx, cy, nRadius)) {
				// What: bottom-up DIB → 버퍼 y는 뒤집혀 저장
				int bufY = fmH - 1 - py;
				int idx = bufY * stride + px * 3;
				fm[idx + 0] = (unsigned char)nVal; // B
				fm[idx + 1] = (unsigned char)nVal; // G
				fm[idx + 2] = (unsigned char)nVal; // R
			}
		}
	}
}

void CglimDlg::UpdateCoordDisplay()
{
//	auto fmt = [](CWnd* pWnd, int idx, CPoint pt, bool valid) {
//		CString s;
//		if (valid) {
//			s.Format(_T("P%d: (%d, %d)"), idx, pt.x, pt.y);
//		}
//		else {
//			s.Format(_T("P%d: -"), idx);
//		}
//		pWnd->SetDlgItemText(IDC_STATIC_P1 + idx - 1, s);
//	};

	// Static 제어를 부모(this) 기준으로 직접 설정
	for (int i = 0; i < 3; i++) {
		CString s;
		if (i < m_nClickCount)
			s.Format(_T("P%d: (%d, %d)"), i + 1, m_pts[i].x, m_pts[i].y);
		else
			s.Format(_T("P%d: -"), i + 1);
		SetDlgItemText(IDC_STATIC_P1 + i, s);
	}
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CglimDlg::OnPaint()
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
		return;
	}

	CPaintDC dc(this);
	CRect rcDraw = GetDrawingRect();
	int W = rcDraw.Width();
	int H = rcDraw.Height();

	// What: 24bpp DIB는 행 바이트 수가 4 배수여야 함 (DWORD align)
	int stride = ((W * 3 + 3) & ~3);

	// What: 픽셀 버퍼 할당 후 흰색(255)으로 초기화
	unsigned char* fm = new unsigned char[(size_t)stride * H];
	memset(fm, 255, (size_t)stride * H);

	// 클릭 점 → 채운 검은 원
	for (int i = 0; i < m_nClickCount; i++) {
		int lx = m_pts[i].x - rcDraw.left;
		int ly = m_pts[i].y - rcDraw.top;
		drawFilledDot(fm, stride, W, H, lx, ly, m_nDotRadius, 0);
	}

	// 외접원 → 검은 테두리 원
	if (m_bCircleValid) {
		int lx = (int)(m_dCx - rcDraw.left);
		int ly = (int)(m_dCy - rcDraw.top);
		drawCircle(fm, stride, W, H, lx, ly, (int)m_dRadius, m_nDotThickness, 0);
	}

	// What: 픽셀 버퍼를 DC에 출력 (bottom-up DIB → biHeight 양수)
	BITMAPINFOHEADER bih = {};
	bih.biSize = sizeof(BITMAPINFOHEADER);
	bih.biWidth = W;
	bih.biHeight = H;    // 양수 = bottom-up (버퍼 y 뒤집힘과 일치)
	bih.biPlanes = 1;
	bih.biBitCount = 24;
	bih.biCompression = BI_RGB;

	BITMAPINFO bi = {};
	bi.bmiHeader = bih;

	SetDIBitsToDevice(
		dc.GetSafeHdc(),
		rcDraw.left, rcDraw.top,   // 화면 출력 위치
		W, H,
		0, 0,                       // 소스 시작점
		0, H,                       // 전체 스캔라인
		fm, &bi, DIB_RGB_COLORS);

	delete[] fm;
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CglimDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CglimDlg::OnLButtonDown(UINT nFlags, CPoint point)
{
	CRect rcDraw = GetDrawingRect();

	if (!rcDraw.PtInRect(point)) {
		CDialogEx::OnLButtonDown(nFlags, point);
		return;
	}

	m_nDotRadius = GetDlgItemInt(IDC_EDIT_DOT_RADIUS);
	m_nDotThickness = GetDlgItemInt(IDC_EDIT_DOT_THICKNESS);

	if (m_nDotRadius < 20) {
		m_nDotRadius = 20;
	}
	if (m_nDotThickness < 10) {
		m_nDotThickness = 10;
	}

	if (m_bCircleValid) {
		double dx = point.x - m_dCx;
		double dy = point.y - m_dCy;

		int r = m_nDotRadius + 4;

		for (int i = 0; i < 3; i++) {
			int dx = point.x - m_pts[i].x;
			int dy = point.y - m_pts[i].y;
			if (dx * dx + dy * dy <= r * r) {
				m_nDraggedPoint = i;
				SetCapture();
				return;
			}
		}

		return;
	}

	if (m_nClickCount < 3) {
		m_pts[m_nClickCount++] = point;
		UpdateCoordDisplay();

		// 3번째 점이 등록됐을 때 외접원 계산
		if (m_nClickCount == 3) {
			m_bCircleValid = CalcCircumscribedCircle(
				m_pts[0], m_pts[1], m_pts[2],
				m_dCx, m_dCy, m_dRadius);

			if (!m_bCircleValid)
				MessageBox(_T("세 점이 일직선입니다. 다른 위치를 선택하세요."),
					_T("경고"), MB_OK | MB_ICONWARNING);
		}

		Invalidate(FALSE); // FALSE: 배경 지우지 않고 갱신 (플리커 감소)
	}

	CDialogEx::OnLButtonDown(nFlags, point);
}

void CglimDlg::OnMouseMove(UINT nFlags, CPoint point)
{
	// Fix: m_bDragging → m_nDraggedPoint
	if (m_nDraggedPoint >= 0) {
		m_pts[m_nDraggedPoint] = point;
		m_bCircleValid = CalcCircumscribedCircle(
			m_pts[0], m_pts[1], m_pts[2],
			m_dCx, m_dCy, m_dRadius);
		UpdateCoordDisplay();
		Invalidate(FALSE);
	}
	CDialogEx::OnMouseMove(nFlags, point);
}

void CglimDlg::OnLButtonUp(UINT nFlags, CPoint point)
{
	if (m_nDraggedPoint >= 0) {
		m_nDraggedPoint = -1;
		ReleaseCapture();
	}
	CDialogEx::OnLButtonUp(nFlags, point);
}


void CglimDlg::OnBnClickedBtnRandom()
{
	if (!m_bCircleValid || m_bThreadRunning) {
		return;
	}

	InterlockedExchange(&m_bThreadRunning, TRUE);

	AfxBeginThread(RandomMoveThread, (LPVOID)this);
}

UINT CglimDlg::RandomMoveThread(LPVOID pParam)
{
	CglimDlg* pDlg = (CglimDlg*)pParam;
	srand((unsigned int)time(nullptr));

	for (int i = 0; i < 10; i++) {
		int dx = (rand() % 161) - 80;
		int dy = (rand() % 161) - 80;
		pDlg->PostMessage(WM_RANDOM_MOVE_STEP, (WPARAM)dx, (LPARAM)dy);
		Sleep(500);
	}

	InterlockedExchange(&pDlg->m_bThreadRunning, FALSE);
	return 0;
}

LRESULT CglimDlg::OnRandomMoveStep(WPARAM wParam, LPARAM lParam)
{
	int dx = (int)(INT_PTR)wParam;
	int dy = (int)(INT_PTR)lParam;

	m_dCx += dx;
	m_dCy += dy;
	for (int i = 0; i < m_nClickCount; i++) {
		m_pts[i].x += dx;
		m_pts[i].y += dy;
	}

	UpdateCoordDisplay();
	Invalidate(FALSE);
	return 0;
}


void CglimDlg::OnBnClickedBtnReset()
{
	m_nClickCount = 0;
	m_bCircleValid = false;
	m_nDraggedPoint = -1;     // Fix: m_bDragging 제거
	m_dCx = m_dCy = m_dRadius = 0;
	UpdateCoordDisplay();
	Invalidate(FALSE);
}