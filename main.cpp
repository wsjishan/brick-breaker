#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#else
#include <GL/freeglut.h>
#endif

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <sstream>
#include <string>
#include <vector>

// Window
const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;

// Bricks
const int BRICK_ROWS = 5;
const int BRICK_COLS = 10;

// Monochrome (black-and-white) theme colors
const float COLOR_GAME_BG[3] = {0.03f, 0.03f, 0.03f};
const float COLOR_FRAME[3] = {0.24f, 0.24f, 0.24f};
const float COLOR_HUD_BG[3] = {0.08f, 0.08f, 0.08f};
const float COLOR_HUD_BORDER[3] = {0.56f, 0.56f, 0.56f};
const float COLOR_HUD_TEXT[3] = {0.94f, 0.94f, 0.94f};
const float COLOR_HUD_ACCENT[3] = {0.76f, 0.76f, 0.76f};
const float COLOR_PANEL_BG[3] = {0.06f, 0.06f, 0.06f};
const float COLOR_PANEL_BORDER_OUTER[3] = {0.82f, 0.82f, 0.82f};
const float COLOR_PANEL_BORDER_INNER[3] = {0.36f, 0.36f, 0.36f};
const float COLOR_TEXT_TITLE[3] = {1.00f, 1.00f, 1.00f};
const float COLOR_TEXT_PRIMARY[3] = {0.88f, 0.88f, 0.88f};
const float COLOR_TEXT_MUTED[3] = {0.66f, 0.66f, 0.66f};
const float COLOR_PADDLE_FILL[3] = {0.90f, 0.90f, 0.90f};
const float COLOR_PADDLE_OUTLINE[3] = {0.42f, 0.42f, 0.42f};
const float COLOR_BALL[3] = {0.98f, 0.98f, 0.98f};
const float COLOR_BRICK_OUTLINE[3] = {0.10f, 0.10f, 0.10f};
const float BRICK_PALETTE[5][3] = {
    {0.90f, 0.90f, 0.90f},
    {0.78f, 0.78f, 0.78f},
    {0.66f, 0.66f, 0.66f},
    {0.54f, 0.54f, 0.54f},
    {0.42f, 0.42f, 0.42f}
};

// Game states
enum GameState {
    START,
    PLAYING,
    WIN,
    GAME_OVER
};

struct Paddle {
    float x;
    float y;
    float w;
    float h;
    float speed;
};

struct Ball {
    float x;
    float y;
    float r;
    float vx;
    float vy;
};

struct Brick {
    float x;
    float y;
    float w;
    float h;
    bool alive;
};

Paddle paddle;
Ball ball;
std::vector<Brick> bricks;

GameState gameState = START;

int score = 0;
int aliveBricks = 0;

const int TIMER_MS = 16;
const int SCORE_PER_BRICK = 10;
const float HUD_MARKER_ROT_SPEED_DEG = 2.0f;

const float PADDLE_WIDTH = 120.0f;
const float PADDLE_HEIGHT = 16.0f;
const float PADDLE_Y = 48.0f;
const float PADDLE_SPEED = 9.0f;

const float BALL_RADIUS = 9.0f;
const float BALL_START_VX = 4.0f;
const float BALL_START_VY = 4.0f;
const float BALL_PADDLE_OFFSET_Y = 2.0f;
const float BALL_MIN_ABS_VX = 1.0f;
const float BALL_MAX_ABS_VX = 7.0f;

const float BRICK_SIDE_MARGIN = 42.0f;
const float BRICK_TOP_START = WINDOW_HEIGHT - 140.0f;
const float BRICK_GAP = 8.0f;
const float BRICK_HEIGHT = 24.0f;

const float PADDLE_BOUNCE_X_FACTOR = 1.2f;

bool leftPressed = false;
bool rightPressed = false;
float hudMarkerAngleDeg = 0.0f;

float viewportScale = 1.0f;

void resetGame();

float clampf(float value, float minValue, float maxValue) {
    return std::max(minValue, std::min(value, maxValue));
}

void startPlaying() {
    resetGame();
    gameState = PLAYING;
}

void resetBallOnPaddle() {
    ball.r = BALL_RADIUS;
    ball.x = paddle.x + paddle.w * 0.5f;
    ball.y = paddle.y + paddle.h + ball.r + BALL_PADDLE_OFFSET_Y;
    ball.vx = BALL_START_VX;
    ball.vy = BALL_START_VY;
}

void configureLetterboxViewport(int w, int h) {
    const int windowWidth = std::max(1, w);
    const int windowHeight = std::max(1, h);

    const float ww = static_cast<float>(windowWidth);
    const float wh = static_cast<float>(windowHeight);
    viewportScale = std::max(0.0001f, std::min(ww / WINDOW_WIDTH, wh / WINDOW_HEIGHT));

    const int viewportWidth = static_cast<int>(std::round(WINDOW_WIDTH * viewportScale));
    const int viewportHeight = static_cast<int>(std::round(WINDOW_HEIGHT * viewportScale));
    const int viewportX = (windowWidth - viewportWidth) / 2;
    const int viewportY = (windowHeight - viewportHeight) / 2;

    glViewport(viewportX, viewportY, viewportWidth, viewportHeight);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, WINDOW_WIDTH, 0.0, WINDOW_HEIGHT, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void playGameOverBeep() {
#if defined(_WIN32)
    MessageBeep(MB_OK);
#else
    std::fputc('\a', stdout);
    std::fflush(stdout);
#endif
}

void drawRect(float x, float y, float w, float h, float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void drawRectColor(float x, float y, float w, float h, const float color[3]) {
    drawRect(x, y, w, h, color[0], color[1], color[2]);
}

void drawRectOutline(float x, float y, float w, float h, float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

void drawRectOutlineColor(float x, float y, float w, float h, const float color[3]) {
    drawRectOutline(x, y, w, h, color[0], color[1], color[2]);
}

void drawPoint(int x, int y) {
    glVertex2i(x, y);
}

void drawLineDDA(float x1, float y1, float x2, float y2, float r, float g, float b) {
    // DDA line algorithm: step equally in x/y and round each plotted pixel.
    float dx = x2 - x1;
    float dy = y2 - y1;
    int steps = static_cast<int>(std::max(std::fabs(dx), std::fabs(dy)));
    if (steps <= 0) {
        return;
    }

    float xInc = dx / static_cast<float>(steps);
    float yInc = dy / static_cast<float>(steps);
    float x = x1;
    float y = y1;

    glColor3f(r, g, b);
    glBegin(GL_POINTS);
    for (int i = 0; i <= steps; ++i) {
        drawPoint(static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y)));
        x += xInc;
        y += yInc;
    }
    glEnd();
}

void drawLineColor(float x1, float y1, float x2, float y2, const float color[3]) {
    drawLineDDA(x1, y1, x2, y2, color[0], color[1], color[2]);
}

void drawMidpointCircleFilled(float cx, float cy, float radius, float r, float g, float b) {
    // Midpoint Circle algorithm with 8-way symmetry; horizontal spans fill the disc.
    int centerX = static_cast<int>(std::lround(cx));
    int centerY = static_cast<int>(std::lround(cy));
    int rad = std::max(1, static_cast<int>(std::lround(radius)));

    int x = 0;
    int y = rad;
    int decision = 1 - rad;

    auto drawSpan = [](int yRow, int xLeft, int xRight) {
        for (int xCol = xLeft; xCol <= xRight; ++xCol) {
            drawPoint(xCol, yRow);
        }
    };

    glColor3f(r, g, b);
    glBegin(GL_POINTS);
    while (x <= y) {
        drawSpan(centerY + y, centerX - x, centerX + x);
        drawSpan(centerY - y, centerX - x, centerX + x);
        drawSpan(centerY + x, centerX - y, centerX + y);
        drawSpan(centerY - x, centerX - y, centerX + y);

        x++;
        if (decision < 0) {
            decision += 2 * x + 1;
        } else {
            y--;
            decision += 2 * (x - y) + 1;
        }
    }
    glEnd();
}

void drawRotatingHudMarker() {
    const float pivotX = WINDOW_WIDTH - 26.0f;
    const float pivotY = WINDOW_HEIGHT - 19.0f;

    // 2D transforms: translate shape to HUD corner, then rotate around that local pivot.
    glPushMatrix();
    glTranslatef(pivotX, pivotY, 0.0f);
    glRotatef(hudMarkerAngleDeg, 0.0f, 0.0f, 1.0f);

    drawLineColor(-2.0f, 0.0f, 7.0f, 0.0f, COLOR_HUD_TEXT);
    drawLineColor(0.0f, 0.0f, -4.0f, 3.0f, COLOR_HUD_BORDER);
    drawLineColor(0.0f, 0.0f, -2.0f, -5.0f, COLOR_HUD_BORDER);

    glPopMatrix();
}

int textWidth(void* font, const std::string& text) {
    int width = 0;
    for (unsigned char c : text) {
        width += glutBitmapWidth(font, c);
    }
    return width;
}

void drawText(float x, float y, const std::string& text, void* font, float r, float g, float b) {
    glColor3f(r, g, b);
    glRasterPos2f(x, y);
    for (unsigned char c : text) {
        glutBitmapCharacter(font, c);
    }
}

void drawTextColor(float x, float y, const std::string& text, void* font, const float color[3]) {
    drawText(x, y, text, font, color[0], color[1], color[2]);
}

float textWorldWidth(void* font, const std::string& text) {
    int pixelWidth = textWidth(font, text);
    float safeScale = std::max(0.0001f, viewportScale);
    return static_cast<float>(pixelWidth) / safeScale;
}

void drawCenteredText(float y, const std::string& text, void* font, float r, float g, float b) {
    float worldWidth = textWorldWidth(font, text);
    float x = (WINDOW_WIDTH - worldWidth) * 0.5f;
    drawText(x, y, text, font, r, g, b);
}

bool circleIntersectsRect(float cx, float cy, float radius,
                          float rx, float ry, float rw, float rh) {
    float dx = cx - clampf(cx, rx, rx + rw);
    float dy = cy - clampf(cy, ry, ry + rh);
    return dx * dx + dy * dy <= radius * radius;
}

void resetGame() {
    score = 0;

    paddle.w = PADDLE_WIDTH;
    paddle.h = PADDLE_HEIGHT;
    paddle.x = (WINDOW_WIDTH - paddle.w) * 0.5f;
    paddle.y = PADDLE_Y;
    paddle.speed = PADDLE_SPEED;

    resetBallOnPaddle();

    bricks.clear();

    const float brickW = (WINDOW_WIDTH - 2.0f * BRICK_SIDE_MARGIN - (BRICK_COLS - 1) * BRICK_GAP) / BRICK_COLS;

    for (int row = 0; row < BRICK_ROWS; ++row) {
        for (int col = 0; col < BRICK_COLS; ++col) {
            bricks.push_back({
                BRICK_SIDE_MARGIN + col * (brickW + BRICK_GAP),
                BRICK_TOP_START - row * (BRICK_HEIGHT + BRICK_GAP),
                brickW,
                BRICK_HEIGHT,
                true
            });
        }
    }

    aliveBricks = static_cast<int>(bricks.size());
    leftPressed = false;
    rightPressed = false;
}

void drawHud() {
    const float hudH = 38.0f;
    const float hudY = WINDOW_HEIGHT - hudH;
    drawRectColor(0.0f, hudY, WINDOW_WIDTH, hudH, COLOR_HUD_BG);
    drawRectOutlineColor(0.0f, hudY, WINDOW_WIDTH, hudH, COLOR_HUD_BORDER);
    drawLineColor(0.0f, hudY + hudH - 1.0f, static_cast<float>(WINDOW_WIDTH), hudY + hudH - 1.0f,
                  COLOR_HUD_ACCENT);

    std::ostringstream ss;
    ss << "SCORE " << score;
    drawTextColor(14.0f, WINDOW_HEIGHT - 24.0f, ss.str(), GLUT_BITMAP_9_BY_15, COLOR_HUD_TEXT);
    drawRotatingHudMarker();
}

void drawBricks() {
    for (int row = 0; row < BRICK_ROWS; ++row) {
        const float* c = BRICK_PALETTE[row % 5];
        for (int col = 0; col < BRICK_COLS; ++col) {
            const Brick& brick = bricks[row * BRICK_COLS + col];
            if (!brick.alive) {
                continue;
            }

            drawRectColor(brick.x, brick.y, brick.w, brick.h, c);
            drawRectOutlineColor(brick.x, brick.y, brick.w, brick.h, COLOR_BRICK_OUTLINE);
            drawRectOutline(brick.x + 1.0f, brick.y + 1.0f, brick.w - 2.0f, brick.h - 2.0f,
                            0.20f, 0.20f, 0.20f);
        }
    }
}

void drawPaddleAndBall() {
    drawRectColor(paddle.x, paddle.y, paddle.w, paddle.h, COLOR_PADDLE_FILL);
    drawRectOutlineColor(paddle.x, paddle.y, paddle.w, paddle.h, COLOR_PADDLE_OUTLINE);
    drawRect(paddle.x + 4.0f, paddle.y + 4.0f, paddle.w - 8.0f, 2.0f, 0.97f, 0.97f, 0.97f);
    drawMidpointCircleFilled(ball.x, ball.y, ball.r, COLOR_BALL[0], COLOR_BALL[1], COLOR_BALL[2]);
}

void drawOverlayPanel(const std::string& title,
                      const std::string& subtitle,
                      const std::string& line3) {
    const float panelW = 500.0f;
    const float panelH = 168.0f;
    const float panelX = (WINDOW_WIDTH - panelW) * 0.5f;
    const float panelY = (WINDOW_HEIGHT - panelH) * 0.5f;

    drawRectColor(panelX, panelY, panelW, panelH, COLOR_PANEL_BG);
    drawRectOutlineColor(panelX, panelY, panelW, panelH, COLOR_PANEL_BORDER_OUTER);
    drawRectOutlineColor(panelX + 2.0f, panelY + 2.0f, panelW - 4.0f, panelH - 4.0f, COLOR_PANEL_BORDER_INNER);
    drawLineColor(panelX + 12.0f, panelY + panelH - 28.0f, panelX + panelW - 12.0f, panelY + panelH - 28.0f,
                  COLOR_PANEL_BORDER_OUTER);

    drawCenteredText(panelY + 109.0f, title, GLUT_BITMAP_9_BY_15,
                     COLOR_TEXT_TITLE[0], COLOR_TEXT_TITLE[1], COLOR_TEXT_TITLE[2]);
    drawCenteredText(panelY + 81.0f, subtitle, GLUT_BITMAP_8_BY_13,
                     COLOR_TEXT_PRIMARY[0], COLOR_TEXT_PRIMARY[1], COLOR_TEXT_PRIMARY[2]);
    drawCenteredText(panelY + 59.0f, line3, GLUT_BITMAP_8_BY_13,
                     COLOR_TEXT_MUTED[0], COLOR_TEXT_MUTED[1], COLOR_TEXT_MUTED[2]);
}

void display() {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    drawRectColor(0.0f, 0.0f, WINDOW_WIDTH, WINDOW_HEIGHT, COLOR_GAME_BG);
    drawRectOutlineColor(1.0f, 1.0f, WINDOW_WIDTH - 2.0f, WINDOW_HEIGHT - 2.0f, COLOR_FRAME);

    if (gameState == START) {
        drawOverlayPanel("BRICK BREAKER", "PRESS ENTER TO START", "ARROW KEYS TO MOVE PADDLE");
    } else {
        drawHud();
        drawBricks();
        drawPaddleAndBall();

        if (gameState == GAME_OVER) {
            drawOverlayPanel("GAME OVER", "PRESS R TO RESTART", "PRESS ESC TO EXIT");
        } else if (gameState == WIN) {
            drawOverlayPanel("YOU WIN!", "ALL BRICKS CLEARED", "PRESS R TO RESTART");
        }
    }

    glutSwapBuffers();
}

void updatePaddle() {
    if (leftPressed == rightPressed) {
        return;
    }

    // 2D translation: update object x-position each frame to move in world space.
    paddle.x += leftPressed ? -paddle.speed : paddle.speed;
    paddle.x = clampf(paddle.x, 0.0f, WINDOW_WIDTH - paddle.w);
}

void handleWallCollision() {
    if (ball.x - ball.r <= 0.0f) {
        ball.x = ball.r;
        ball.vx = std::fabs(ball.vx);
    } else if (ball.x + ball.r >= WINDOW_WIDTH) {
        ball.x = WINDOW_WIDTH - ball.r;
        ball.vx = -std::fabs(ball.vx);
    }

    if (ball.y + ball.r >= WINDOW_HEIGHT) {
        ball.y = WINDOW_HEIGHT - ball.r;
        ball.vy = -std::fabs(ball.vy);
    }
}

void handlePaddleCollision() {
    float paddleTop = paddle.y + paddle.h;
    bool inX = ball.x >= paddle.x - ball.r && ball.x <= paddle.x + paddle.w + ball.r;
    bool touchingTop = ball.y - ball.r <= paddleTop && ball.y - ball.r >= paddle.y;

    if (ball.vy < 0.0f && inX && touchingTop) {
        ball.y = paddleTop + ball.r;
        ball.vy = std::fabs(ball.vy);

        float paddleCenter = paddle.x + paddle.w * 0.5f;
        float offset = (ball.x - paddleCenter) / (paddle.w * 0.5f);
        offset = clampf(offset, -1.0f, 1.0f);

        ball.vx += offset * PADDLE_BOUNCE_X_FACTOR;
        ball.vx = clampf(ball.vx, -BALL_MAX_ABS_VX, BALL_MAX_ABS_VX);

        if (std::fabs(ball.vx) < BALL_MIN_ABS_VX) {
            ball.vx = (ball.vx < 0.0f) ? -BALL_MIN_ABS_VX : BALL_MIN_ABS_VX;
        }
    }
}

void handleBrickCollision() {
    for (Brick& brick : bricks) {
        if (!brick.alive || !circleIntersectsRect(ball.x, ball.y, ball.r, brick.x, brick.y, brick.w, brick.h)) {
            continue;
        }

        brick.alive = false;
        score += SCORE_PER_BRICK;
        aliveBricks--;
        if (aliveBricks <= 0) {
            gameState = WIN;
        }

        float previousX = ball.x - ball.vx;

        bool hitSide = previousX + ball.r <= brick.x || previousX - ball.r >= brick.x + brick.w;
        if (hitSide) {
            ball.vx = -ball.vx;
        } else {
            ball.vy = -ball.vy;
        }

        break;
    }
}

void updateGame() {
    if (gameState != PLAYING) {
        return;
    }

    updatePaddle();

    // 2D translation: ball position changes every frame by velocity (dx, dy).
    ball.x += ball.vx;
    ball.y += ball.vy;

    handleWallCollision();
    handlePaddleCollision();
    handleBrickCollision();

    if (ball.y + ball.r < 0.0f) {
        gameState = GAME_OVER;
        playGameOverBeep();
    }
}

void timer(int) {
    updateGame();
    // Angle update drives rotation animation each frame.
    hudMarkerAngleDeg += HUD_MARKER_ROT_SPEED_DEG;
    if (hudMarkerAngleDeg >= 360.0f) {
        hudMarkerAngleDeg -= 360.0f;
    }
    glutPostRedisplay();
    glutTimerFunc(TIMER_MS, timer, 0);
}

void keyboardDown(unsigned char key, int, int) {
    if (key == 27) {
        std::exit(0);
    }

    if (key == 13 && gameState == START) {
        startPlaying();
        return;
    }

    if ((key == 'r' || key == 'R') && (gameState == WIN || gameState == GAME_OVER)) {
        startPlaying();
    }
}

void specialDown(int key, int, int) {
    if (key == GLUT_KEY_LEFT || key == GLUT_KEY_RIGHT) {
        (key == GLUT_KEY_LEFT ? leftPressed : rightPressed) = true;
    }
}

void specialUp(int key, int, int) {
    if (key == GLUT_KEY_LEFT || key == GLUT_KEY_RIGHT) {
        (key == GLUT_KEY_LEFT ? leftPressed : rightPressed) = false;
    }
}

void reshape(int w, int h) {
    configureLetterboxViewport(w, h);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);

    const int screenWidth = glutGet(GLUT_SCREEN_WIDTH);
    const int screenHeight = glutGet(GLUT_SCREEN_HEIGHT);
    const int windowX = std::max(0, (screenWidth - WINDOW_WIDTH) / 2);
    const int windowY = std::max(0, (screenHeight - WINDOW_HEIGHT) / 2);
    glutInitWindowPosition(windowX, windowY);

    glutCreateWindow("Brick Breaker - OpenGL/GLUT");

    configureLetterboxViewport(WINDOW_WIDTH, WINDOW_HEIGHT);
    resetGame();
    gameState = START;

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboardDown);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);
    glutReshapeFunc(reshape);
    glutTimerFunc(TIMER_MS, timer, 0);

    glutMainLoop();
    return 0;
}
