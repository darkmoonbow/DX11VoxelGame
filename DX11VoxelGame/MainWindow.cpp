#include <windows.h>
#include <iostream>

#include "MainWindow.hpp"
#include "globals.hpp"

PCWSTR MainWindow::ClassName() const {
	return L"MainWindow";
}

LRESULT MainWindow::HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) {
	switch (uMsg) {
	case WM_CREATE: {
		return 0;
	}
	case WM_LBUTTONDOWN: {
		leftMouseDown = true;
		return 0;
	}
	case WM_LBUTTONUP: {
		leftMouseDown = false;

		mouseAction = MouseAction::Left;
		return 0;
	}
	case WM_MBUTTONUP: {
		std::cout << "RIGHTUP" << std::endl;

		mouseAction = MouseAction::Right;
		return 0;
	}

	case WM_MOUSEWHEEL: {
		const size_t slots = 9;
		const int threshold = 120;
		short delta = GET_WHEEL_DELTA_WPARAM(wParam);

		

		if (delta > 0) {
			//up
			selectedSlot++;

			mouseAction = MouseAction::ScrollUp;
		}
		else if (delta < 0) {
			//down

			if (selectedSlot == 0) {
				selectedSlot = slots - 1;
				return 0;
			}

			selectedSlot--;


			mouseAction = MouseAction::ScrollDown;
		}

		selectedSlot %= slots;
		

		return 0;
	}
	case WM_DESTROY:
		//saveFlag = true; // comment out for debugging
		
		PostQuitMessage(0);

		return 0;
	}

	return DefWindowProc(m_hwnd, uMsg, wParam, lParam);
}