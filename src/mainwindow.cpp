#include "mainwindow.h"

#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <implot3d.h>

#include <QKeyEvent>
#include <QMouseEvent>
#include <QWheelEvent>

#include <array>
#include <cmath>

// Helper to translate Qt Key to ImGuiKey
static ImGuiKey QtKeyToImGuiKey(int key)
{
    switch (key)
    {
    case Qt::Key_Tab:
        return ImGuiKey_Tab;
    case Qt::Key_Left:
        return ImGuiKey_LeftArrow;
    case Qt::Key_Right:
        return ImGuiKey_RightArrow;
    case Qt::Key_Up:
        return ImGuiKey_UpArrow;
    case Qt::Key_Down:
        return ImGuiKey_DownArrow;
    case Qt::Key_PageUp:
        return ImGuiKey_PageUp;
    case Qt::Key_PageDown:
        return ImGuiKey_PageDown;
    case Qt::Key_Home:
        return ImGuiKey_Home;
    case Qt::Key_End:
        return ImGuiKey_End;
    case Qt::Key_Insert:
        return ImGuiKey_Insert;
    case Qt::Key_Delete:
        return ImGuiKey_Delete;
    case Qt::Key_Backspace:
        return ImGuiKey_Backspace;
    case Qt::Key_Space:
        return ImGuiKey_Space;
    case Qt::Key_Enter:
    case Qt::Key_Return:
        return ImGuiKey_Enter;
    case Qt::Key_Escape:
        return ImGuiKey_Escape;
    case Qt::Key_Control:
        return ImGuiKey_LeftCtrl;
    case Qt::Key_Shift:
        return ImGuiKey_LeftShift;
    case Qt::Key_Alt:
        return ImGuiKey_LeftAlt;
    default:
        if (key >= Qt::Key_A && key <= Qt::Key_Z)
            return static_cast<ImGuiKey>(ImGuiKey_A + (key - Qt::Key_A));
        if (key >= Qt::Key_0 && key <= Qt::Key_9)
            return static_cast<ImGuiKey>(ImGuiKey_0 + (key - Qt::Key_0));
        return ImGuiKey_None;
    }
}

// ==========================================
// GLWidget Implementation
// ==========================================
GLWidget::GLWidget(QWidget *parent)
    : QOpenGLWidget(parent)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    // Trigger ~60 FPS updates for dynamic 3D plotting
    connect(&m_updateTimer, &QTimer::timeout, this, QOverload<>::of(&GLWidget::update));
    m_updateTimer.start(33);
}

GLWidget::~GLWidget()
{
    m_updateTimer.stop();
    makeCurrent();
    ImGui_ImplOpenGL3_Shutdown();
    ImPlot3D::DestroyContext();
    ImGui::DestroyContext();
    doneCurrent();
}

void GLWidget::initializeGL()
{
    // Initialize GLAD with Qt's proc loader
    bool ok = gladLoadGLLoader([](const char *name) -> void * {
        return reinterpret_cast<void *>(QOpenGLContext::currentContext()->getProcAddress(name));
    });

    if (!ok)
    {
        qFatal("Failed to initialize GLAD using Qt OpenGL context!");
    }

    // Dear ImGui & ImPlot3D Setup
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot3D::CreateContext();

    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();
    ImGui_ImplOpenGL3_Init("#version 330");

    m_timer.start();
}

void GLWidget::resizeGL(int w, int h)
{
    glViewport(0, 0, w, h);
}

void GLWidget::paintGL()
{
    glClearColor(0.12f, 0.12f, 0.14f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    ImGuiIO &io = ImGui::GetIO();
    io.DisplaySize = ImVec2(static_cast<float>(width()), static_cast<float>(height()));
    float dpr = static_cast<float>(devicePixelRatio());
    io.DisplayFramebufferScale = ImVec2(dpr, dpr);

    float dt = static_cast<float>(m_timer.restart()) / 1000.0f;
    io.DeltaTime = dt > 0.0f ? dt : (1.0f / 60.0f);

    // Update dynamic 3D helix data
    static float phase = 0.0f;
    phase += io.DeltaTime * 1.5f;

    constexpr int N = 200;
    std::array<float, N> xs{};
    std::array<float, N> ys{};
    std::array<float, N> zs{};
    for (int i = 0; i < N; ++i)
    {
        float t = static_cast<float>(i) / static_cast<float>(N - 1);
        float angle = t * 6.0f * 3.14159265f + phase;
        xs[i] = 0.5f + 0.35f * std::cos(angle);
        ys[i] = 0.5f + 0.35f * std::sin(angle);
        zs[i] = t;
    }

    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();

    // Fill the window cleanly
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);
    ImGui::Begin("ImPlot3D", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

    if (ImPlot3D::BeginPlot("Dynamic 3D Helix", ImVec2(-1.0f, -1.0f)))
    {
        ImPlot3D::PlotLine("Helix", xs.data(), ys.data(), zs.data(), N);
        ImPlot3D::EndPlot();
    }

    ImGui::End();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

// Input handling
void GLWidget::mousePressEvent(QMouseEvent *event)
{
    int button = -1;
    if (event->button() == Qt::LeftButton)
        button = 0;
    if (event->button() == Qt::RightButton)
        button = 1;
    if (event->button() == Qt::MiddleButton)
        button = 2;

    if (button != -1)
        ImGui::GetIO().AddMouseButtonEvent(button, true);

    update();
}

void GLWidget::mouseReleaseEvent(QMouseEvent *event)
{
    int button = -1;
    if (event->button() == Qt::LeftButton)
        button = 0;
    if (event->button() == Qt::RightButton)
        button = 1;
    if (event->button() == Qt::MiddleButton)
        button = 2;

    if (button != -1)
        ImGui::GetIO().AddMouseButtonEvent(button, false);

    update();
}

void GLWidget::mouseMoveEvent(QMouseEvent *event)
{
    ImGui::GetIO().AddMousePosEvent(static_cast<float>(event->position().x()),
                                    static_cast<float>(event->position().y()));
    update();
}

void GLWidget::wheelEvent(QWheelEvent *event)
{
    QPoint numPixels = event->pixelDelta();
    QPoint numDegrees = event->angleDelta() / 8;

    if (!numPixels.isNull())
    {
        ImGui::GetIO().AddMouseWheelEvent(static_cast<float>(numPixels.x()) * 0.1f,
                                          static_cast<float>(numPixels.y()) * 0.1f);
    }
    else if (!numDegrees.isNull())
    {
        ImGui::GetIO().AddMouseWheelEvent(static_cast<float>(numDegrees.x()) / 15.0f,
                                          static_cast<float>(numDegrees.y()) / 15.0f);
    }
    update();
}

void GLWidget::keyPressEvent(QKeyEvent *event)
{
    ImGuiKey imguiKey = QtKeyToImGuiKey(event->key());
    if (imguiKey != ImGuiKey_None)
    {
        ImGui::GetIO().AddKeyEvent(imguiKey, true);
    }
    if (!event->text().isEmpty())
    {
        ImGui::GetIO().AddInputCharactersUTF8(event->text().toUtf8().constData());
    }
    update();
}

void GLWidget::keyReleaseEvent(QKeyEvent *event)
{
    ImGuiKey imguiKey = QtKeyToImGuiKey(event->key());
    if (imguiKey != ImGuiKey_None)
    {
        ImGui::GetIO().AddKeyEvent(imguiKey, false);
    }
    update();
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Qt 6 + ImPlot3D + OpenGL 3.3 Core");
    resize(500, 500);

    m_glWidget = new GLWidget(this);
    setCentralWidget(m_glWidget);
}
