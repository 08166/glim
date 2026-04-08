
// glimDlg.h : header file
//

#pragma once
#include <cmath>
#include <ctime>

#define WM_RANDOM_MOVE_STEP (WM_USER + 1)

// CglimDlg dialog
class CglimDlg : public CDialogEx
{
// Construction
public:
	CglimDlg(CWnd* pParent = nullptr);	// standard constructor

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_GLIM_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support


// Implementation
protected:
	HICON m_hIcon;

	CPoint m_pts[3]; // 사용자가 클릭한 좌표 저장
	int m_nClickCount; // 현재 등록된 점 수 (0-3)

	double m_dCx, m_dCy; // 세점으로 계산된 외접원의 중심과 반지름
	double m_dRadius;
	bool m_bCircleValid; // 외접원이 유효한지 (세 점이 일직선이면 false)

	int m_nDraggedPoint;

	int m_nDotRadius; // 클릭 지점 작은 원의 반지름
	int m_nDotThickness; // 클릭 지점 작은 원의 테두리 두께
	
	volatile LONG m_bThreadRunning; // 스레드 실행 중 여부 

	// 세 점으로 외접원 계산
	bool CalcCircumscribedCircle(CPoint p1, CPoint p2, CPoint p3, double& cx, double& cy, double& radius);

	bool isInCircle(int x, int y, int nXCenter, int nYCenter, int nRadius);

	// Ellipse 금지 -> Polyline 으로 원 직접 그리기
	void drawFilledDot(unsigned char* fm, int stride, int fmW, int fmH,int cx, int cy, int nRadius, int nVal);
	void drawCircle(unsigned char* fm, int stride, int fmW, int fmH, int cx, int cy, int nRadius, int penWidth, int nVal);

	// 좌표 static Test 갱신
	void UpdateCoordDisplay();

	// 드로잉 영역 rect 반환 (다이얼로그 상단 - 컨트롤 위)
	CRect GetDrawingRect();

	// 랜덤 이동 워커 스레드 (static: 스레드 진입점은 멤버 함수 불가)
	static UINT RandomMoveThread(LPVOID pParam);


	// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnBnClickedBtnRandom();
	afx_msg void OnBnClickedBtnReset();
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg LRESULT OnRandomMoveStep(WPARAM wParam, LPARAM lParam);

};
