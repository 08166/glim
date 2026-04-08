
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

	CPoint m_pts[3]; 
	int m_nClickCount;

	double m_dCx, m_dCy; 
	double m_dRadius;
	bool m_bCircleValid;

	int m_nDraggedPoint;

	int m_nDotRadius; 
	int m_nDotThickness;
	
	volatile LONG m_bThreadRunning;

	bool CalcCircumscribedCircle(CPoint p1, CPoint p2, CPoint p3, double& cx, double& cy, double& radius);

	bool isInCircle(int x, int y, int nXCenter, int nYCenter, int nRadius);

	void drawFilledDot(unsigned char* fm, int stride, int fmW, int fmH,int cx, int cy, int nRadius, int nVal);
	void drawCircle(unsigned char* fm, int stride, int fmW, int fmH, int cx, int cy, int nRadius, int penWidth, int nVal);

	void UpdateCoordDisplay();

	CRect GetDrawingRect();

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
