#ifndef WINDOWSDRAGSHAKEDETECTOR_H
#define WINDOWSDRAGSHAKEDETECTOR_H

#include <QObject>

#include <atomic>
#include <thread>

#include <Windows.h>

#include "shakedetector.h"

class WindowsDragShakeDetector : public QObject
{
    Q_OBJECT

public:
    explicit WindowsDragShakeDetector(QObject *parent = nullptr);
    ~WindowsDragShakeDetector() override;

signals:
    // sourcePid: process owning the window the drag started in (0 if unknown).
    void shakeDetected(quint32 sourcePid);

private:
    static LRESULT CALLBACK mouseProc(int nCode, WPARAM wParam, LPARAM lParam);

    void workerLoop();
    void handleMove(int absoluteX);
    void handleButton(bool pressed, POINT pt);

    static WindowsDragShakeDetector *instance;
    static HHOOK mouseHook;

    std::thread worker;
    std::atomic<bool> running{false};
    std::atomic<DWORD> threadId{0};

    bool leftPressed = false;
    bool haveLastAbsoluteX = false;
    int lastAbsoluteX = 0;
    DWORD dragSourcePid = 0;

    ShakeDetector detector;
};

#endif // WINDOWSDRAGSHAKEDETECTOR_H
