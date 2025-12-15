#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include"stdc++.h"
#include<iostream>
#include <gl/glut.h>
using namespace std;

using namespace std;

const double PI = acos(-1.0);

class vec {
public:
    double x, y, z;
    vec(double a = 0, double b = 0, double c = 0) {
        x = a; y = b; z = c;
    }
    vec operator + (const vec& v) const { return vec(x + v.x, y + v.y, z + v.z); }
    vec operator * (const float& r) const { return vec(x * r, y * r, z * r); }
    double operator * (const vec& v) const { return x * v.x + y * v.y + z * v.z; }
};
class Destination {
public:
    vec a;
    vec b;
    Destination(double ax, double ay, double bx, double by) {
        a.x = ax; a.y = ay; a.z = 0;
        b.x = bx; b.y = by; b.z = 0;
    }
};

int windowWidth = 800, windowHeight = 600;
int mapFlag = 0;//是否开启上帝视角
double playerRadius = 0;
int playerRadiusFlag = 0;
int gameOver = 0;
static GLuint texName;
vec pos(450, 450, 25);//相机位置
vec l(0, -1, 0);//相机看的方向
vec r(-1, 0, 0);//与l方向垂直
vec u(0, 0, 1);//相机的法线方向
vec temp_pos(0, 0, 0);
vec temp_l(0, 0, 0);
//终点
Destination destination(-250, -250, -300, -250);
//墙砖位置
double** box;
int boxCount;

void CountNumber(string address)
{
    ifstream inFile(address.c_str());
    string line;
    while (getline(inFile, line))
    {
        boxCount++;
    }
}
int ReadMap(string address)
{
    box = new double* [boxCount];
    for (int i = 0; i < boxCount; i++)
    {
        box[i] = new double[5];
    }
    int j = 0;
    double v1, v2, v3, v4, v5;
    ifstream inFile(address.c_str());
    string line;
    while (getline(inFile, line))
    {
        istringstream ss(line);
        ss >> v1 >> v2 >> v3 >> v4 >> v5;
        box[j][0] = v1;
        box[j][1] = v2;
        box[j][2] = v3;
        box[j][3] = v4;
        box[j][4] = v5;
        j++;
    }
    return 0;
}
//画个球
void drawSphere(double radius, int thetaCuts, int phiCuts)
{
    vec points[100][100];//圆环 高度
    double h, r;
    // 两个角 定义半圆
    for (int i = 0; i <= thetaCuts; i++)
    {
        h = radius * cos(((double)i / (double)thetaCuts) * (PI / 2));
        r = radius * sin(((double)i / (double)thetaCuts) * (PI / 2));
        for (int j = 0; j <= phiCuts; j++)
        {
            points[i][j].x = r * cos(((double)j / (double)phiCuts) * 2 * PI);
            points[i][j].y = r * sin(((double)j / (double)phiCuts) * 2 * PI);
            points[i][j].z = h;
        }
    }
    for (int i = 0; i < thetaCuts; i++)
    {
        for (int j = 0; j < phiCuts; j++)
        {
            glBegin(GL_QUADS);
            {
                //上半球
                glVertex3f(points[i][j].x, points[i][j].y, points[i][j].z);
                glVertex3f(points[i][j + 1].x, points[i][j + 1].y, points[i][j + 1].z);
                glVertex3f(points[i + 1][j + 1].x, points[i + 1][j + 1].y, points[i + 1][j + 1].z);
                glVertex3f(points[i + 1][j].x, points[i + 1][j].y, points[i + 1][j].z);
                //下半球
                glVertex3f(points[i][j].x, points[i][j].y, -points[i][j].z);
                glVertex3f(points[i][j + 1].x, points[i][j + 1].y, -points[i][j + 1].z);
                glVertex3f(points[i + 1][j + 1].x, points[i + 1][j + 1].y, -points[i + 1][j + 1].z);
                glVertex3f(points[i + 1][j].x, points[i + 1][j].y, -points[i + 1][j].z);
            }
            glEnd();
        }
    }
}
//6个面 一个墙块
void drawWallGeneric(GLenum mode, double ax, double ay, double bx, double by, double height, double width)
{
    glEnable(mode);
    /*如果target是GL_TEXTURE_ENV，并且pname是GL_TEXTURE_ENV_MODE，param必须是GL_DECAL,GL_MODULATE,GL_BLEND,GL_ADD或GL_COMBINE之一,
    它们表示纹理值应该如何与被处理的片段颜色值进行组合,如果pname是GL_TEXTURE_ENV_COLOR，那么param就是包含了4个浮点值（RGBA）的数组*/
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_DECAL);//GL_DECAL在这种模式下所有的光照效果都是无效的，OpenGL将仅依据纹理贴图来绘制物体的表面
    glBindTexture(GL_TEXTURE_2D, texName);

    double cx, cy, dx, dy;
    cx = ax;
    cy = ay + width;

    dx = bx;
    dy = by + width;

    glPushMatrix();
    {
        glBegin(GL_QUADS);
        glTexCoord2f(0.0, 0.0); glVertex3f(ax, ay, 0);
        glTexCoord2f(0.0, 1.0); glVertex3f(bx, by, 0);
        glTexCoord2f(1.0, 1.0); glVertex3f(bx, by, height);
        glTexCoord2f(1.0, 0.0); glVertex3f(ax, ay, height);
        glEnd();
    }
    glPopMatrix();

    glPushMatrix();
    {
        glBegin(GL_QUADS);
        glTexCoord2f(0.0, 0.0); glVertex3f(cx, cy, 0);
        glTexCoord2f(0.0, 1.0); glVertex3f(dx, dy, 0);
        glTexCoord2f(1.0, 1.0); glVertex3f(dx, dy, height);
        glTexCoord2f(1.0, 0.0); glVertex3f(cx, cy, height);
        glEnd();
    }
    glPopMatrix();

    glPushMatrix();
    {
        glTranslatef(0, 0, height);
        glBegin(GL_QUADS);
        glTexCoord2f(0.0, 0.0); glVertex3f(ax, ay, 0);
        glTexCoord2f(0.0, 1.0); glVertex3f(bx, by, 0);
        glTexCoord2f(1.0, 1.0); glVertex3f(dx, dy, 0);
        glTexCoord2f(1.0, 0.0); glVertex3f(cx, cy, 0);
        glEnd();
    }
    glPopMatrix();

    glPushMatrix();
    {
        glBegin(GL_QUADS);
        glTexCoord2f(0.0, 0.0); glVertex3f(ax, ay, height);
        glTexCoord2f(0.0, 1.0); glVertex3f(bx, by, height);
        glTexCoord2f(1.0, 1.0); glVertex3f(dx, dy, height);
        glTexCoord2f(1.0, 0.0); glVertex3f(cx, cy, height);
        glEnd();
    }
    glPopMatrix();

    glPushMatrix();
    {
        glBegin(GL_QUADS);
        glTexCoord2f(0.0, 0.0); glVertex3f(ax, ay, 0);
        glTexCoord2f(0.0, 1.0); glVertex3f(ax, ay, height);
        glTexCoord2f(1.0, 1.0); glVertex3f(cx, cy, height);
        glTexCoord2f(1.0, 0.0); glVertex3f(cx, cy, 0);
        glEnd();
    }
    glPopMatrix();

    glPushMatrix();
    {
        glBegin(GL_QUADS);
        glTexCoord2f(0.0, 0.0); glVertex3f(bx, by, 0);
        glTexCoord2f(0.0, 1.0); glVertex3f(bx, by, height);
        glTexCoord2f(1.0, 1.0); glVertex3f(dx, dy, height);
        glTexCoord2f(1.0, 0.0); glVertex3f(dx, dy, 0);
        glEnd();
    }
    glPopMatrix();

    glDisable(GL_TEXTURE_2D);
}
void buildTheMaze()
{
    //画终点色块
    glColor3f(0.1, 0.5, 0.1);
    drawWallGeneric(GL_TEXTURE_1D, destination.a.x, destination.a.y, destination.b.x, destination.b.y, 50, 50);
    //画玩家
    glColor3f(0.1, 0.2, 0.3);
    glPushMatrix();
    {
        glTranslated(temp_pos.x, temp_pos.y, temp_pos.z);
        drawSphere(playerRadius, 50, 50);
        glTranslated(-temp_pos.x, -temp_pos.y, -temp_pos.z);
    }
    glPopMatrix();

    //建立迷宫
    for (int i = 0; i < boxCount; i++) {
        drawWallGeneric(GL_TEXTURE_2D, box[i][0], box[i][1], box[i][2], box[i][3], 50, box[i][4]);
    }
}
//游戏结束界面
void output(int x, int y, int z, float r, float g, float b, int portX, int portY, int portWidth, int portHeight, void* font, string str)
{
    glViewport(portX, portY, portWidth, portHeight);
    glColor3f(r, g, b);
    glRasterPos2f(x, y);
    int len, i;
    len = (int)str.size();
    for (i = 0; i < len; i++)
    {
        glutBitmapCharacter(font, str[i]);
    }
}
bool isGameOver()
{
    return destination.a.x >= pos.x && destination.b.x <= pos.x && destination.a.y <= pos.y && destination.b.y + 50 >= pos.y;
}
bool isCollision()
{
    for (int i = 0; i < boxCount; i++) {
        if (box[i][0] >= pos.x && box[i][2] <= pos.x && box[i][1] <= pos.y && box[i][3] + box[i][4] >= pos.y) { return true; }
    }
    return false;
}
void drawMaze()
{
    if (!isGameOver())
    {
        //画地板
        glColor3f(0.30, 0.20, 0.10);
        drawWallGeneric(GL_TEXTURE_1D, 500, -500, -500, -500, 0, 1000);

        //画迷宫
        buildTheMaze();
    }
    else {
        //游戏结束
        string str = "Mission accomplished";
        l.x = 150;
        l.y = 150;
        gameOver = 1;
        output(0, 0, 0, 0, 1, 0, 0, 0, 500, 500, (void*)GLUT_BITMAP_9_BY_15, str);//GLUT_BITMAP_9_BY_15一种固定宽度字体,每个字符都放在一个9x15像素的矩形框内
    }
}
vec normalize(vec a) {
    double c = sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
    a.x = a.x / c;
    a.y = a.y / c;
    a.z = a.z / c;
    return a;
}
vec cross(vec a, vec b) {
    vec c;
    c.x = a.y * b.z - b.y * a.z;
    c.y = a.z * b.x - a.x * b.z;
    c.z = a.x * b.y - a.y * b.x;
    return c;
}
//旋转：点 旋转轴 旋转角度
vec rotate(vec a, vec b, double angle) {
    angle = (angle * PI) / 360;
    vec p = a, q = b * sin(angle);
    double w1 = cos(angle);
    double w2 = 0;

    vec c = cross(q, p) + p * w1 + q * w2;
    double w3 = w1 * w2 - a * b;

    vec q_1 = q * (-1);
    vec d = cross(c, q_1) + q_1 * w3 + c * w1;

    return d;
}
void keyboardListener(unsigned char key, int x, int y)
{
    double angle;
    if (gameOver == 0)
    {
        switch (key)
        {
        case '1': {
            l = rotate(l, u, 4);
            r = normalize(cross(l, u));
            break;
        }
        case '2': {
            l = rotate(l, u, -4);
            r = normalize(cross(l, u));
            break;
        }
        case '3': {
            l = rotate(l, r, 4);
            break;
        }
        case '4': {
            l = rotate(l, r, -4);
            break;
        }
        case '5': {
            l.z = 0;
            r.z = 0;
            break;
        }
        case 's':
            if (mapFlag == 0)
            {
                mapFlag = 1;
                temp_pos.x = pos.x;
                temp_pos.y = pos.y;
                temp_pos.z = pos.z;
                temp_l.x = l.x;
                temp_l.y = l.y;
                temp_l.z = l.z;
                //上帝视角 俯视向前看
                pos.x = -50;
                pos.y = 100;
                pos.z = 990;
                l.x = 0;
                l.y = 0;
                l.z = -1;
                l = rotate(l, r, 0.6);

            }
            else {
                mapFlag = 0;
                pos.x = temp_pos.x;
                pos.y = temp_pos.y;
                pos.z = temp_pos.z;
                l.x = temp_l.x;
                l.y = temp_l.y;
                l.z = temp_l.z;

            }
        default:
            break;
        }
    }
}
void specialKeyListener(int key, int x, int y)
{
    if (gameOver == 0)
    {
        switch (key)
        {
        case GLUT_KEY_DOWN:
            double unit;
            if (isCollision()) {
                unit = sqrt(l.x * l.x + l.y * l.y + l.z * l.z) / 20;
                pos.x = pos.x + l.x / unit;
                pos.y = pos.y + l.y / unit;
            }
            else {
                unit = sqrt(l.x * l.x + l.y * l.y + l.z * l.z) / 5;
                pos.x = pos.x - l.x / unit;
                pos.y = pos.y - l.y / unit;
            }
            break;
        case GLUT_KEY_UP:
            if (isCollision()) {
                unit = sqrt(l.x * l.x + l.y * l.y + l.z * l.z) / 20;
                pos.x = pos.x - l.x / unit;
                pos.y = pos.y - l.y / unit;
            }
            else {
                unit = sqrt(l.x * l.x + l.y * l.y + l.z * l.z) / 5;
                pos.x = pos.x + l.x / unit;
                pos.y = pos.y + l.y / unit;
            }
            break;
        case GLUT_KEY_RIGHT:
            if (isCollision()) {
                unit = sqrt(r.x * r.x + r.y * r.y + r.z * r.z) / 20;
                pos.x = pos.x - r.x / unit;
                pos.y = pos.y - r.y / unit;
            }
            else {
                unit = sqrt(r.x * r.x + r.y * r.y + r.z * r.z) / 5;
                pos.x = pos.x + r.x / unit;
                pos.y = pos.y + r.y / unit;
            }
            break;
        case GLUT_KEY_LEFT:
            if (isCollision()) {
                unit = sqrt(r.x * r.x + r.y * r.y + r.z * r.z) / 20;
                pos.x = pos.x + r.x / unit;
                pos.y = pos.y + r.y / unit;
            }
            else {
                unit = sqrt(r.x * r.x + r.y * r.y + r.z * r.z) / 5;
                pos.x = pos.x - r.x / unit;
                pos.y = pos.y - r.y / unit;
            }
            break;
        default:
            break;
        }
    }
}
void display()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glClearColor(0.0, 0.0, 0.0, 1);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    //摄像机位置 看的方向 头顶法向方向
    gluLookAt(pos.x, pos.y, pos.z, pos.x + l.x, pos.y + l.y, pos.z + l.z, u.x, u.y, u.z);
    glMatrixMode(GL_MODELVIEW);

    drawMaze();

    glutSwapBuffers();
}
void animate()
{
    //上帝视角的动画
    if (mapFlag == 1 && playerRadiusFlag == 0)
    {
        playerRadius++;
        if (playerRadius == 20) playerRadiusFlag = 1;

    }
    else if (mapFlag == 1 && playerRadiusFlag == 1)
    {
        playerRadius--;
        if (playerRadius == 1) playerRadiusFlag = 0;
    }
    //正常视角隐藏球
    else if (mapFlag == 0)
    {
        playerRadius = 0;
        playerRadiusFlag = 0;
    }
    glutPostRedisplay();
}

void init()
{
    glEnable(GL_DEPTH_TEST);
    glClearColor(0, 0, 0, 1);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(80, 1, 1, 1000.0);

    //加载地图
    string fileName = "D:/VSprojects/opengl lab2demo2/map.txt";
    CountNumber(fileName);
    ReadMap(fileName);

    //加载纹理
    glGenTextures(1, &texName);//创建纹理
    glBindTexture(GL_TEXTURE_2D, texName);//绑定纹理
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load("D:/VSprojects/opengl lab2demo2/wall1.jpg", &width, &height, &nrChannels, 0);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);//生成纹理
}
int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitWindowSize(windowWidth, windowHeight);
    glutInitWindowPosition(300, 200);
    glutInitDisplayMode(GLUT_DEPTH | GLUT_DOUBLE | GLUT_RGB);
    glutCreateWindow("实验2");
    init();

    glutDisplayFunc(display);
    glutIdleFunc(animate);
    glutKeyboardFunc(keyboardListener);
    glutSpecialFunc(specialKeyListener);

    glutMainLoop();
}