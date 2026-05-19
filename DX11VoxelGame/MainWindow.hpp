#pragma once
#include "BaseWindow.hpp"
#include "windows.h"

class MainWindow : public BaseWindow<MainWindow> {
public:
	PCWSTR ClassName() const override;
	LRESULT HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam);

};