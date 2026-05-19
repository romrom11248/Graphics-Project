// town and bridge scene
// window 1400x700
// keys: S = switch scene, D = day/night (scene 1), F = moon shape (scene 1 night)
//       R = rain on/off (scene 2), I/K = car speed up/down
//       1/2 = truck speed, 3/4 = ship speed
//       P = move small boat upward (scene 2) — stops at the far shore
// mouse: click on boat in scene 1 -> diagonal movement on/off
//        click on truck in scene 2 -> truck stops/starts

#include <GL/glut.h>
#include <math.h>
#include <stdio.h>

bool  isDay     = true;
int   scene     = 1;
bool  halfMoon  = true;
bool  isRaining = false;
bool  truckStopped = false;   // scene 2 truck click toggle

// movement and speeds
// L->R: offset starts at -W (just off left edge)
// R->L: offset starts at 0  (just off right edge)
float car_       = -224;  float carSpeed       = 3.0f;   // car L->R, W=224
float truck_     = 0;     float truckSpeed     = 2.0f;   // truck R->L, W=237
float ship_      = -408;  float shipSpeed      = 1.0f;   // ship L->R, W=408 (after 1.2 scale)
float boat2_     = 0;     float boat2Speed     = 1.5f;   // boat2 R->L, W=176
float boatSmall_ = -100;  float boatSmallSpeed = 0.8f;   // boatSmall L->R, W=100
float rain_      = 0;     float rainSpeed      = 6.0f;
float angle1     = 0;   // windmill blade angle
float propAngle  = 0;
float propSpeed  = 15.0f;

   // ship propeller angle
float beaconScale = 1.0f; // pulsing beacon scale (now used for lighthouse light)

// scene 2 small boat — vertical offset driven by P key (only goes up).
// boat is drawn at ty=50, height=28. far shore is at y=325.
// max travel = 325 - 50 - 28 = 247 px before the boat top touches the shore.
float boatSmallY          = 0;
float boatSmallStep       = 4.0f;
const float boatSmallYMax = 15.0f;

// per-cloud offsets — each cloud drifts on its OWN counter, just like every other
// moving object. each one resets independently while off-screen, so nothing ever
// pops, regardless of speed differences.
// base x positions: cloud1=245, cloud2=705, cloud3=965, cloud4=1100
float cloud1_ = 0;    float cloud1Speed = 0.40f;
float cloud2_ = 0;    float cloud2Speed = 0.55f;
float cloud3_ = 0;    float cloud3Speed = 0.45f;
float cloud4_ = 0;    float cloud4Speed = 0.50f;

// scene 1 diagonal boat (mouse click toggles)
float boatX     = 0;
float boatY     = 0;
float boatScale = 1.0f;
bool  boatMove  = false;
int   boatDir   = 1;

bool rota=true;

void circle(float r, float g, float b, float radius, float cx, float cy)
{
    glColor3f(r, g, b);
    glBegin(GL_POLYGON);
    for (int i = 0; i < 100; i++) {
        float a = i * 2.0f * 3.14159f / 100.0f;
        glVertex2f(cx + radius * cos(a), cy + radius * sin(a));
    }
    glEnd();
}










void drawText(float x, float y, const char* s)
{
    glRasterPos2f(x, y);
    while (*s) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *s++);
}

void grid()
{
    // fine grid — every 20px
    glColor3f(0.88f, 0.88f, 0.88f);
    glBegin(GL_LINES);
    for (int x = 0; x <= 1400; x += 20) { glVertex2f(x, 0); glVertex2f(x, 700); }
    for (int y = 0; y <=  700; y += 20) { glVertex2f(0, y); glVertex2f(1400, y); }
    glEnd();

    // major grid — every 100px
    glColor3f(0.65f, 0.65f, 0.70f);
    glBegin(GL_LINES);
    for (int x = 0; x <= 1400; x += 100) { glVertex2f(x, 0); glVertex2f(x, 700); }
    for (int y = 0; y <=  700; y += 100) { glVertex2f(0, y); glVertex2f(1400, y); }
    glEnd();

    // coordinate labels on bottom and left edges
    glColor3f(0.20f, 0.20f, 0.20f);
    char buf[8];
    for (int x = 100; x < 1400; x += 100) { sprintf(buf,"%d",x); drawText(x+2, 4, buf); }
    for (int y = 100; y < 700;  y += 100) { sprintf(buf,"%d",y); drawText(2, y+2, buf); }
}








// sun, moon, stars
void sun(float cx, float cy)
{
    circle(1.00f, 0.92f, 0.40f, 50, cx, cy);
    circle(1.00f, 0.95f, 0.20f, 45, cx, cy);
}
void moon(float cx, float cy)
{
    circle(1.00f, 1.00f, 0.80f, 38, cx, cy);
    circle(0.08f, 0.08f, 0.22f, 33, cx + 14, cy + 8);
}
void fullMoon(float cx, float cy) { circle(1.00f, 1.00f, 0.80f, 38, cx, cy); }

void stars()
{
    glColor3f(1, 1, 1);
    glPointSize(2.5f);
    glBegin(GL_POINTS);
        glVertex2f( 120, 600); glVertex2f( 240, 560); glVertex2f( 380, 620);
        glVertex2f( 520, 580); glVertex2f( 660, 640); glVertex2f( 800, 570);
        glVertex2f( 940, 610); glVertex2f(1080, 560); glVertex2f(1220, 620);
        glVertex2f( 180, 500); glVertex2f( 440, 520); glVertex2f( 720, 490);
        glVertex2f( 980, 510); glVertex2f(1280, 480); glVertex2f(  80, 460);
    glEnd();
    glPointSize(1.0f);
}

// shared cloud body drawing — takes an offset so it can be reused for all clouds.
// w=130 h=60 (approx single cloud bounding box)
void cloudCore(float cx, float cy, float offset, bool dark)
{
    glPushMatrix(); glTranslatef(cx + offset, cy, 0);
    if (dark) {
        circle(0.30f, 0.30f, 0.35f, 22,    0,  28);
        circle(0.25f, 0.25f, 0.30f, 35,   33,  32);
        circle(0.28f, 0.28f, 0.33f, 28,   17,   6);
        circle(0.30f, 0.30f, 0.35f, 35,   63,  28);
        circle(0.22f, 0.22f, 0.28f, 28,  113,  30);
        circle(0.26f, 0.26f, 0.32f, 18,   85,   0);
    } else {
        circle(1.00f, 1.00f, 1.00f, 22,    0,  28);
        circle(0.94f, 0.94f, 0.96f, 35,   33,  32);
        circle(0.98f, 0.98f, 0.98f, 28,   17,   6);
        circle(1.00f, 1.00f, 1.00f, 35,   63,  28);
        circle(0.92f, 0.92f, 0.94f, 28,  113,  30);
        circle(0.96f, 0.96f, 0.98f, 18,   85,   0);
    }
    glPopMatrix();
}

// one wrapper per cloud — each one passes its own offset to cloudCore.
void cloudAt1(float cx, float cy, bool dark) { cloudCore(cx, cy, cloud1_, dark); }
void cloudAt2(float cx, float cy, bool dark) { cloudCore(cx, cy, cloud2_, dark); }
void cloudAt3(float cx, float cy, bool dark) { cloudCore(cx, cy, cloud3_, dark); }
void cloudAt4(float cx, float cy, bool dark) { cloudCore(cx, cy, cloud4_, dark); }

void sky()
{
    if (isDay) glColor3f(0.53f, 0.78f, 0.98f);
    else       glColor3f(0.08f, 0.08f, 0.22f);
    glBegin(GL_QUADS);
        glVertex2f(   0, 320); glVertex2f(1400, 320);
        glVertex2f(1400, 700); glVertex2f(   0, 700);
    glEnd();
    if (isDay) {
        sun(1180, 580);
        cloudAt1( 245, 572, false); cloudAt2( 705, 612, false); cloudAt3( 965, 527, false);
    } else {
        stars();
        if (halfMoon) moon(180, 580);
        else          fullMoon(180, 580);
        cloudAt2( 705, 612, false); cloudAt3( 965, 527, false);
    }
}

// scene 2 stormy sky (rain mode)
void skyRain()
{
    glColor3f(0.22f, 0.24f, 0.30f);
    glBegin(GL_QUADS);
        glVertex2f(   0, 320); glVertex2f(1400, 320);
        glVertex2f(1400, 700); glVertex2f(   0, 700);
    glEnd();
    cloudAt1( 245, 572, true);
    cloudAt2( 705, 612, true);
    cloudAt3( 965, 527, true);
    cloudAt4(1100, 590, true);
}

// scene 2 normal sky (no rain)
void skyScene2Clear()
{
    glColor3f(0.53f, 0.78f, 0.98f);
    glBegin(GL_QUADS);
        glVertex2f(   0, 320); glVertex2f(1400, 320);
        glVertex2f(1400, 700); glVertex2f(   0, 700);
    glEnd();
    sun(1180, 580);
    cloudAt1( 245, 572, false); cloudAt2( 705, 612, false); cloudAt3( 965, 527, false);
}

void rainDrops()
{
    glColor3f(0.65f, 0.78f, 0.95f);
    glLineWidth(1.5f);

    // shift the whole batch of drops down by rain_
    glPushMatrix();
    glTranslatef(0, -rain_, 0);


    //just like normal motion using translation, using 2 pass cause screen cant be blank without rain droplets
    //, using a random numer like thing to plot drops
    for (int pass = 0; pass < 2; pass++) {
        glPushMatrix();
        glTranslatef(0, pass * 700, 0);

        glBegin(GL_LINES);
        for (int i = 0; i < 200; i++) {
            float baseX = (i * 73) % 1400;
            float baseY = (i * 47) % 700;
            glVertex2f(baseX,     baseY + 10);
            glVertex2f(baseX - 2, baseY);
        }
        glEnd();

        glPopMatrix();
    }

    glPopMatrix();
    glLineWidth(1.0f); //back to before for others
}

void mountains() //no translation
{
    if (isRaining && scene == 2)      glColor3f(0.20f, 0.22f, 0.28f);
    else if (isDay)                   glColor3f(0.55f, 0.62f, 0.75f);
    else                              glColor3f(0.14f, 0.17f, 0.28f);
    glBegin(GL_TRIANGLES);
        glVertex2f(   0, 400); glVertex2f( 320, 400); glVertex2f( 160, 540); glEnd();
    glBegin(GL_TRIANGLES);
        glVertex2f( 260, 400); glVertex2f( 600, 400); glVertex2f( 440, 560); glEnd();
    glBegin(GL_TRIANGLES);
        glVertex2f( 540, 400); glVertex2f( 880, 400); glVertex2f( 720, 530); glEnd();
    glBegin(GL_TRIANGLES);
        glVertex2f( 820, 400); glVertex2f(1160, 400); glVertex2f(1000, 555); glEnd();
    glBegin(GL_TRIANGLES);
        glVertex2f(1100, 400); glVertex2f(1400, 400); glVertex2f(1260, 520); glEnd();

    if (isRaining && scene == 2)      glColor3f(0.10f, 0.14f, 0.16f);
    else if (isDay)                   glColor3f(0.42f, 0.52f, 0.42f);
    else                              glColor3f(0.08f, 0.14f, 0.22f);
    glBegin(GL_TRIANGLES);
        glVertex2f(   0, 400); glVertex2f( 240, 400); glVertex2f( 110, 480); glEnd();
    glBegin(GL_TRIANGLES);
        glVertex2f( 360, 400); glVertex2f( 680, 400); glVertex2f( 520, 490); glEnd();
    glBegin(GL_TRIANGLES);
        glVertex2f( 760, 400); glVertex2f(1080, 400); glVertex2f( 920, 485); glEnd();
    glBegin(GL_TRIANGLES);
        glVertex2f(1180, 400); glVertex2f(1400, 400); glVertex2f(1290, 470); glEnd();
//scene 1 nighttime

    if (isDay && !(isRaining && scene == 2)) {
        glColor3f(0.95f, 0.95f, 0.98f);
        glBegin(GL_TRIANGLES);
            glVertex2f(135, 510); glVertex2f(185, 510); glVertex2f(160, 540); glEnd();
        glBegin(GL_TRIANGLES);
            glVertex2f(415, 530); glVertex2f(465, 530); glVertex2f(440, 560); glEnd();
        glBegin(GL_TRIANGLES);
            glVertex2f(695, 500); glVertex2f(745, 500); glVertex2f(720, 530); glEnd();
        glBegin(GL_TRIANGLES);
            glVertex2f(975, 525); glVertex2f(1025,525); glVertex2f(1000,555); glEnd();
        glBegin(GL_TRIANGLES);
            glVertex2f(1235,490); glVertex2f(1285,490); glVertex2f(1260,520); glEnd();
    }
}

void farShore()
{
    if (isRaining && scene == 2) glColor3f(0.10f, 0.20f, 0.12f);
    else if (isDay)              glColor3f(0.25f, 0.55f, 0.25f);
    else                         glColor3f(0.06f, 0.18f, 0.08f);
    glBegin(GL_QUADS);
        glVertex2f(   0, 360); glVertex2f(1400, 360);
        glVertex2f(1400, 400); glVertex2f(   0, 400);
    glEnd();
}
void farShore2()
{
    if (isRaining && scene == 2) glColor3f(0.10f, 0.20f, 0.12f);
    else if (isDay)              glColor3f(0.25f, 0.55f, 0.25f);
    else                         glColor3f(0.06f, 0.18f, 0.08f);
    glBegin(GL_QUADS);
        glVertex2f(   0, 325); glVertex2f(1400, 325);
        glVertex2f(1400, 400); glVertex2f(   0, 400);
    glEnd();
}

// w=96 h=160
void tree(float tx, float ty)
{
    glPushMatrix(); glTranslatef(tx, ty, 0);
    glColor3f(0.55f, 0.27f, 0.07f);
    glBegin(GL_QUADS);
        glVertex2f(36,  0); glVertex2f(53,  0); glVertex2f(53, 80); glVertex2f(36, 80); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(51, 35); glVertex2f(74, 55); glVertex2f(74, 62); glVertex2f(49, 42); glEnd();
    circle(0.13f, 0.55f, 0.13f, 26,  64,  82);
    circle(0.20f, 0.63f, 0.24f, 25,  96,  92);
    circle(0.24f, 0.70f, 0.44f, 22,  74, 110);
    circle(0.18f, 0.55f, 0.34f, 22,  58, 138);
    circle(0.00f, 0.50f, 0.00f, 20,  42, 110);
    circle(0.13f, 0.55f, 0.13f, 21,  46,  84);
    circle(0.00f, 0.39f, 0.00f, 24,  18,  78);
    circle(0.24f, 0.70f, 0.44f, 25,   0,  96);
    circle(0.18f, 0.55f, 0.34f, 22,  16, 122);
    glPopMatrix();
}
// w=32 h=54
void smallTree(float tx, float ty)
{
    glPushMatrix(); glTranslatef(tx, ty, 0);
    glColor3f(0.45f, 0.25f, 0.08f);
    glBegin(GL_QUADS);
        glVertex2f(10,  0); glVertex2f(16,  0); glVertex2f(16, 25); glVertex2f(10, 25); glEnd();
    circle(0.18f, 0.55f, 0.18f, 12,   5, 30);
    circle(0.24f, 0.65f, 0.30f, 13,  19, 32);
    circle(0.15f, 0.50f, 0.18f, 11,  13, 42);
    glPopMatrix();
}

// w=180 h=130
void hut01(float tx, float ty)
{
    glPushMatrix(); glTranslatef(tx, ty, 0);
    glColor3f(0.55f, 0.27f, 0.07f);
    glBegin(GL_QUADS);
        glVertex2f(20,  0); glVertex2f(160,  0); glVertex2f(160, 65); glVertex2f(20, 65); glEnd();
    glColor3f(0.80f, 0.52f, 0.25f);
    glBegin(GL_QUADS);
        glVertex2f(0, 60); glVertex2f(180, 60); glVertex2f(140,130); glVertex2f(40,130); glEnd();
    glColor3f(1.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
        glVertex2f(55,  0); glVertex2f(97,  0); glVertex2f(97, 50); glVertex2f(55, 50); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(115, 20); glVertex2f(148, 20); glVertex2f(148, 46); glVertex2f(115, 46); glEnd();
    glPopMatrix();
}
// w=170 h=112
void hut02(float tx, float ty)
{
    glPushMatrix(); glTranslatef(tx, ty, 0);
    glColor3f(0.545f, 0.27f, 0.075f);
    glBegin(GL_QUADS);
        glVertex2f(14, 14); glVertex2f(74, 0); glVertex2f(74, 56); glVertex2f(14, 63); glEnd();
    glBegin(GL_TRIANGLES);
        glVertex2f(14, 63); glVertex2f(74, 56); glVertex2f(39, 103); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(74, 0); glVertex2f(158, 14); glVertex2f(158, 57); glVertex2f(74, 56); glEnd();
    glColor3f(0.80f, 0.52f, 0.25f);
    glBegin(GL_QUADS);
        glVertex2f(71, 50); glVertex2f(170, 57); glVertex2f(134, 112); glVertex2f(31, 112); glEnd();
    glColor3f(0.745f, 0.52f, 0.25f);
    glBegin(GL_QUADS);
        glVertex2f(0, 49); glVertex2f(14, 63); glVertex2f(39, 103); glVertex2f(32, 112); glEnd();
    glColor3f(1.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
        glVertex2f(42, 28); glVertex2f(59, 24); glVertex2f(59, 41); glVertex2f(42, 42); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(112, 8); glVertex2f(140, 12); glVertex2f(140, 55); glVertex2f(112, 53); glEnd();
    glPopMatrix();
}
// w=148 h=135
void hut03(float tx, float ty)
{
    glPushMatrix(); glTranslatef(tx, ty, 0);
    glColor3f(0.75f, 0.82f, 0.55f);
    glBegin(GL_QUADS);
        glVertex2f(14, 0); glVertex2f(134, 0); glVertex2f(134, 70); glVertex2f(14, 70); glEnd();
    glColor3f(0.55f, 0.30f, 0.10f);
    glBegin(GL_TRIANGLES);
        glVertex2f(0, 70); glVertex2f(148, 70); glVertex2f(74, 135); glEnd();
    glColor3f(0.30f, 0.18f, 0.05f);
    glBegin(GL_QUADS);
        glVertex2f(60, 0); glVertex2f(88, 0); glVertex2f(88, 45); glVertex2f(60, 45); glEnd();
    glColor3f(1.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
        glVertex2f(28, 28); glVertex2f(49, 28); glVertex2f(49, 55); glVertex2f(28, 55); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(99, 28); glVertex2f(120, 28); glVertex2f(120, 55); glVertex2f(99, 55); glEnd();
    glPopMatrix();
}

// w=90 h=160 (including rotating blade arc)
void windmill(float tx, float ty)
{
    glPushMatrix(); glTranslatef(tx, ty, 0);
    glColor3f(1.0f, 0.0f, 0.0f);
    glBegin(GL_QUADS);
        glVertex2f(35, 0); glVertex2f(55, 0); glVertex2f(55, 30); glVertex2f(35, 30); glEnd();
    glColor3f(1, 1, 1);
    glBegin(GL_QUADS);
        glVertex2f(38, 30); glVertex2f(52, 30); glVertex2f(50, 110); glVertex2f(40, 110); glEnd();

    glPushMatrix();
        glTranslatef(45, 110, 0);
        glRotatef(angle1, 0, 0, 1);
        glTranslatef(-45, -110, 0);
        glColor3f(0.4f, 0.7f, 1.0f);
        glBegin(GL_QUADS);
            glVertex2f(42,110); glVertex2f(48,110); glVertex2f(50,150); glVertex2f(40,150); glEnd();
        glBegin(GL_TRIANGLES);
            glVertex2f(40,150); glVertex2f(50,150); glVertex2f(45,160); glEnd();
        glBegin(GL_QUADS);
            glVertex2f(45,107); glVertex2f(45,113); glVertex2f(80,116); glVertex2f(80,104); glEnd();
        glBegin(GL_TRIANGLES);
            glVertex2f(80,104); glVertex2f(80,116); glVertex2f(90,110); glEnd();
        glBegin(GL_QUADS);
            glVertex2f(42,110); glVertex2f(48,110); glVertex2f(50, 70); glVertex2f(40, 70); glEnd();
        glBegin(GL_TRIANGLES);
            glVertex2f(40,70); glVertex2f(50,70); glVertex2f(45,60); glEnd();
        glBegin(GL_QUADS);
            glVertex2f(45,107); glVertex2f(45,113); glVertex2f(10,116); glVertex2f(10,104); glEnd();
        glBegin(GL_TRIANGLES);
            glVertex2f(10,104); glVertex2f(10,116); glVertex2f(0,110); glEnd();
    glPopMatrix();
    circle(1.0f, 1.0f, 0.0f, 5, 45, 110);
    glPopMatrix();
}

// w=62 h=92
void lampPost(float tx, float ty)
{
    glPushMatrix(); glTranslatef(tx, ty, 0);
    glColor3f(0.50f, 0.50f, 0.50f);
    glBegin(GL_QUADS);
        glVertex2f(28, 0); glVertex2f(34, 0); glVertex2f(34, 90); glVertex2f(28, 90); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(9, 85); glVertex2f(53, 85); glVertex2f(53, 92); glVertex2f(9, 92); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(49, 78); glVertex2f(61, 78); glVertex2f(58, 88); glVertex2f(52, 88); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(1, 78); glVertex2f(13, 78); glVertex2f(10, 88); glVertex2f(4, 88); glEnd();
    if (!isDay || (isRaining && scene == 2)) {
        glColor3f(1.0f, 1.0f, 0.40f);
        glBegin(GL_QUADS); //lights
            glVertex2f(48, 73); glVertex2f(62, 73); glVertex2f(59, 80); glVertex2f(51, 80); glEnd();
        glBegin(GL_QUADS);
            glVertex2f(0, 73); glVertex2f(14, 73); glVertex2f(11, 80); glVertex2f(3, 80); glEnd();
    }
    glPopMatrix();
}

// w=60 h=115
void lighthouse(float tx, float ty)
{
    glPushMatrix(); glTranslatef(tx, ty, 0);
    glColor3f(0.75f, 0.75f, 0.75f);
    glBegin(GL_QUADS);
        glVertex2f(0, 0); glVertex2f(60, 0); glVertex2f(60, 8); glVertex2f(0, 8); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(5, 8); glVertex2f(55, 8); glVertex2f(55, 16); glVertex2f(5, 16); glEnd();
    glColor3f(0.90f, 0.10f, 0.10f);
    glBegin(GL_QUADS);
        glVertex2f(10, 16); glVertex2f(50, 16); glVertex2f(50, 30); glVertex2f(10, 30); glEnd();
    glColor3f(1, 1, 1);
    glBegin(GL_QUADS);
        glVertex2f(10, 30); glVertex2f(50, 30); glVertex2f(50, 44); glVertex2f(10, 44); glEnd();
    glColor3f(0.90f, 0.10f, 0.10f);
    glBegin(GL_QUADS);
        glVertex2f(10, 44); glVertex2f(50, 44); glVertex2f(50, 58); glVertex2f(10, 58); glEnd();
    glColor3f(1, 1, 1);
    glBegin(GL_QUADS);
        glVertex2f(10, 58); glVertex2f(50, 58); glVertex2f(50, 72); glVertex2f(10, 72); glEnd();
    glColor3f(0, 0, 0);
    glBegin(GL_QUADS);
        glVertex2f(25, 24); glVertex2f(35, 24); glVertex2f(35, 34); glVertex2f(25, 34); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(25, 50); glVertex2f(35, 50); glVertex2f(35, 60); glVertex2f(25, 60); glEnd();
    glColor3f(0.0f, 0.0f, 0.6f);
    glBegin(GL_QUADS);
        glVertex2f(16, 72); glVertex2f(44, 72); glVertex2f(44, 88); glVertex2f(16, 88); glEnd();
    circle(0.85f, 0.10f, 0.10f, 12, 30, 92);
    glColor3f(0.85f, 0.10f, 0.10f);
    glBegin(GL_QUADS);
        glVertex2f(29, 100); glVertex2f(31, 100); glVertex2f(31, 115); glVertex2f(29, 115); glEnd();
//now comes the actual beeping light
if(isRaining && scene==2){
    glPushMatrix();
        glTranslatef(30, 80, 0);
        glScalef(beaconScale, beaconScale, 1.0f);
        circle(1.0f, 0.95f, 0.50f, 13, 0, 0);
        circle(1.0f, 1.0f, 0.80f, 9, 0, 0);
    glPopMatrix();
}else{
    glPushMatrix();
        glTranslatef(30, 80, 0);
    circle(1.0f, 1.0f, 0.80f, 13, 0, 0);
        circle(1.0f, 1.0f, 0.80f, 9, 0, 0);
            glPopMatrix();

}

    glPopMatrix();
}

// w=100 h=28 L->R
// uses BOTH boatSmall_ (horizontal drift) AND boatSmallY (P-key vertical lift)
void boatSmall(float tx, float ty)
{
    glPushMatrix(); glTranslatef(tx + boatSmall_, ty + boatSmallY, 0);
    glColor3f(0.55f, 0.27f, 0.07f);
    glBegin(GL_QUADS);
        glVertex2f(10, 0); glVertex2f(90, 0); glVertex2f(100, 11); glVertex2f(0, 11); glEnd();
    glColor3f(0.80f, 0.52f, 0.25f);
    glBegin(GL_QUADS);
        glVertex2f(32, 11); glVertex2f(68, 11); glVertex2f(68, 22); glVertex2f(32, 22); glEnd();
    glColor3f(0, 0, 0);
    glBegin(GL_QUADS);
        glVertex2f(18, 11); glVertex2f(20, 11); glVertex2f(20, 28); glVertex2f(18, 28); glEnd();
    glPopMatrix();
}

// w=176 h=50
void boat(float tx, float ty)
{
    glPushMatrix();
    glTranslatef(tx + boatX, ty + boatY, 0);
    glScalef(boatScale, boatScale, 1.0f); //default size for all, changed the size in my actual world later using scaling,
    glColor3f(0.55f, 0.27f, 0.07f);
    glBegin(GL_QUADS);
        glVertex2f(18, 0); glVertex2f(158, 0); glVertex2f(176, 20); glVertex2f(0, 20); glEnd();
    glColor3f(0.80f, 0.52f, 0.25f);
    glBegin(GL_QUADS);
        glVertex2f(56, 20); glVertex2f(120, 20); glVertex2f(120, 40); glVertex2f(56, 40); glEnd();
    glColor3f(0, 0, 0);
    glBegin(GL_QUADS);
        glVertex2f(32, 20); glVertex2f(35, 20); glVertex2f(35, 50); glVertex2f(32, 50); glEnd();
    glPopMatrix();
}

// w=176 h=50 R->L
void boat2(float tx, float ty)
{
    glPushMatrix(); glTranslatef(tx + boat2_, ty, 0);
    glColor3f(0.55f, 0.27f, 0.07f);
    glBegin(GL_QUADS);
        glVertex2f(18, 0); glVertex2f(158, 0); glVertex2f(176, 20); glVertex2f(0, 20); glEnd();
    glColor3f(0.80f, 0.52f, 0.25f);
    glBegin(GL_QUADS);
        glVertex2f(56, 20); glVertex2f(120, 20); glVertex2f(120, 40); glVertex2f(56, 40); glEnd();
    glColor3f(0, 0, 0);
    glBegin(GL_QUADS);
        glVertex2f(32, 20); glVertex2f(35, 20); glVertex2f(35, 50); glVertex2f(32, 50); glEnd();
    glPopMatrix();
}

// w=408 h=168 (with 1.2 scale)  L->R
void ship(float tx, float ty)
{
    glPushMatrix(); glTranslatef(tx + ship_, ty, 0);
    glScalef(1.2f, 1.2f, 1.0f);

    glColor3f(0.45f, 0.10f, 0.40f);
    glBegin(GL_QUADS);
        glVertex2f(45, 0); glVertex2f(315, 0); glVertex2f(315, 16); glVertex2f(25, 16); glEnd();
    glColor3f(0.85f, 0.10f, 0.10f);
    glBegin(GL_QUADS);
        glVertex2f(25, 16); glVertex2f(315, 16); glVertex2f(340, 40); glVertex2f(0, 40); glEnd();
    glColor3f(0.95f, 0.95f, 0.90f);
    glBegin(GL_QUADS);
        glVertex2f(14, 40); glVertex2f(280, 40); glVertex2f(278, 62); glVertex2f(15, 62); glEnd();
    glBegin(GL_TRIANGLES);
        glVertex2f(280, 40); glVertex2f(332, 40); glVertex2f(280, 62); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(78, 62); glVertex2f(170, 62); glVertex2f(170, 88); glVertex2f(78, 88); glEnd();

    glColor3f(0.40f, 0.70f, 1.0f);
    glBegin(GL_QUADS);
        glVertex2f(85, 66); glVertex2f(105, 66); glVertex2f(105, 82); glVertex2f(85, 82); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(112, 66); glVertex2f(132, 66); glVertex2f(132, 82); glVertex2f(112, 82); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(139, 66); glVertex2f(159, 66); glVertex2f(159, 82); glVertex2f(139, 82); glEnd();

    glColor3f(1.0f, 0.55f, 0.0f);
    glBegin(GL_QUADS);
        glVertex2f(150, 88); glVertex2f(170, 88); glVertex2f(170, 140); glVertex2f(150, 140); glEnd();
    glColor3f(0, 0, 0);
    glBegin(GL_QUADS);
        glVertex2f(210, 62); glVertex2f(228, 62); glVertex2f(228, 114); glVertex2f(210, 114); glEnd();
//now the rotating propell


    glPushMatrix();
        glTranslatef(15, 18, 0); //location wise
        glRotatef(propAngle, 0, 0, 1); //z axis about
        glColor3f(0.20f, 0.20f, 0.20f); //random
        glBegin(GL_QUADS);
            glVertex2f(-18, -3); glVertex2f(18, -3);
            glVertex2f( 18,  3); glVertex2f(-18, 3);
        glEnd();
        glBegin(GL_QUADS);
            glVertex2f(-14, -12); glVertex2f(-8, -15);
            glVertex2f( 14,  12); glVertex2f( 8, 15);
        glEnd();
        glBegin(GL_QUADS);
            glVertex2f(-14,  12); glVertex2f(-8, 15);
            glVertex2f( 14, -12); glVertex2f( 8, -15);
        glEnd();
        circle(0.50f, 0.50f, 0.50f, 4, 0, 0);
    glPopMatrix();

    glPopMatrix();
}


// when flip is actually -1
// w=224 h=62 L->R (in this scene car uses flip=-1 to face right)
void car(float tx, float ty, float flip) //forgot about the opposite side direction of object, jsut to make do
{
    glPushMatrix();
    glTranslatef(tx + car_, ty, 0);
    if (flip < 0) glTranslatef(224, 0, 0); //about Y axis , approximate car width
    glScalef(flip, 1.0f, 1.0f); //if -1: mirroring , regular
    glColor3f(1.0f, 0.0f, 0.0f);
    glBegin(GL_QUADS);
        glVertex2f(31, 42); glVertex2f(176, 42); glVertex2f(161, 62); glVertex2f(46, 62); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(18, 20); glVertex2f(188, 20); glVertex2f(188, 42); glVertex2f(18, 42); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(6, 22); glVertex2f(18, 22); glVertex2f(18, 38); glVertex2f(6, 38); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(188, 22); glVertex2f(216, 22); glVertex2f(216, 38); glVertex2f(188, 38); glEnd();
    glColor3f(0.53f, 0.81f, 0.92f);
    glBegin(GL_QUADS);
        glVertex2f(51, 42); glVertex2f(101, 42); glVertex2f(96, 60); glVertex2f(56, 60); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(106, 42); glVertex2f(156, 42); glVertex2f(151, 60); glVertex2f(111, 60); glEnd();
    glColor3f(1.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
        glVertex2f(3, 28); glVertex2f(11, 28); glVertex2f(11, 36); glVertex2f(3, 36); glEnd();
    glColor3f(1.0f, 0.50f, 0.10f);
    glBegin(GL_QUADS);
        glVertex2f(211, 26); glVertex2f(219, 26); glVertex2f(219, 34); glVertex2f(211, 34); glEnd();
    glColor3f(0.75f, 0.75f, 0.75f);
    glBegin(GL_QUADS);
        glVertex2f(0, 18); glVertex2f(18, 18); glVertex2f(18, 22); glVertex2f(0, 22); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(211, 18); glVertex2f(224, 18); glVertex2f(224, 22); glVertex2f(211, 22); glEnd();
    circle(0.10f, 0.10f, 0.10f, 17,  48, 12); //chakaa
    circle(0.75f, 0.75f, 0.75f,  8,  48, 12);
    circle(0.10f, 0.10f, 0.10f, 17, 160, 12);
    circle(0.75f, 0.75f, 0.75f,  8, 160, 12);
    glPopMatrix();
}


// bounding box [tx + truck_, tx + truck_ + 237] horizontally. for mouse cursor, and Y constant since only moves , horizontally
// w=237 h=78 R->L
void truck(float tx, float ty, float flip)
{
    glPushMatrix();
    glTranslatef(tx + truck_, ty, 0);
    if (flip < 0) glTranslatef(237, 0, 0); //again flips about width length far,,, Y axis
    glScalef(flip, 1.0f, 1.0f);

    // cab body (red)
    glColor3f(0.85f, 0.10f, 0.10f);
    glBegin(GL_QUADS);
        glVertex2f(15, 20); glVertex2f(85, 20); glVertex2f(85, 60); glVertex2f(15, 60); glEnd();
    // small bumper at the very front
    glBegin(GL_QUADS);
        glVertex2f(5, 22); glVertex2f(15, 22); glVertex2f(15, 42); glVertex2f(5, 42); glEnd();

    // cab window
    glColor3f(0.53f, 0.81f, 0.92f);
    glBegin(GL_QUADS);
        glVertex2f(27, 42); glVertex2f(77, 42); glVertex2f(73, 58); glVertex2f(31, 58); glEnd();

    // cargo box (blue)
    glColor3f(0.15f, 0.30f, 0.85f);
    glBegin(GL_QUADS);
        glVertex2f(87, 20); glVertex2f(235, 20); glVertex2f(235, 78); glVertex2f(87, 78); glEnd();

    // cargo panel divider lines
    glColor3f(0.08f, 0.18f, 0.55f);
    glBegin(GL_LINES);
        glVertex2f(135, 22); glVertex2f(135, 76);
        glVertex2f(185, 22); glVertex2f(185, 76);
        glVertex2f(233, 22); glVertex2f(233, 76);
    glEnd();

    // small yellow headlight
    glColor3f(1.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
        glVertex2f(2, 28); glVertex2f(9, 28); glVertex2f(9, 36); glVertex2f(2, 36); glEnd();

    // axle strips
    glColor3f(0.75f, 0.75f, 0.75f);
    glBegin(GL_QUADS);
        glVertex2f(0, 18); glVertex2f(17, 18); glVertex2f(17, 22); glVertex2f(0, 22); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(230, 18); glVertex2f(237, 18); glVertex2f(237, 22); glVertex2f(230, 22); glEnd();

    // three wheels
    circle(0.10f, 0.10f, 0.10f, 17,  47, 12);
    circle(0.75f, 0.75f, 0.75f,  8,  47, 12);
    circle(0.10f, 0.10f, 0.10f, 17, 135, 12);
    circle(0.75f, 0.75f, 0.75f,  8, 135, 12);
    circle(0.10f, 0.10f, 0.10f, 17, 205, 12);
    circle(0.75f, 0.75f, 0.75f,  8, 205, 12);

    glPopMatrix();
}

// w=25 h=64 (with 0.7 scale)
void adult(float tx, float ty, float r, float g, float b)
{
    glPushMatrix(); glTranslatef(tx, ty, 0);
    glScalef(0.7f, 0.7f, 1.0f);
    glColor3f(0.15f, 0.20f, 0.45f);
    glBegin(GL_QUADS);
        glVertex2f(9, 0); glVertex2f(17, 0); glVertex2f(17, 36); glVertex2f(9, 36); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(19, 0); glVertex2f(27, 0); glVertex2f(27, 36); glVertex2f(19, 36); glEnd();
    glColor3f(0.10f, 0.10f, 0.10f);
    glBegin(GL_QUADS);
        glVertex2f(6, 0); glVertex2f(17, 0); glVertex2f(17, 4); glVertex2f(6, 4); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(19, 0); glVertex2f(30, 0); glVertex2f(30, 4); glVertex2f(19, 4); glEnd();
    glColor3f(r, g, b); //skin color
    glBegin(GL_QUADS);
        glVertex2f(5, 36); glVertex2f(31, 36); glVertex2f(31, 72); glVertex2f(5, 72); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(0, 36); glVertex2f(5, 36); glVertex2f(5, 68); glVertex2f(0, 68); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(31, 36); glVertex2f(36, 36); glVertex2f(36, 68); glVertex2f(31, 68); glEnd();
    circle(0.96f, 0.80f, 0.65f, 10, 18, 82);
    glColor3f(0.20f, 0.10f, 0.05f);
    glBegin(GL_QUADS);
        glVertex2f(9, 85); glVertex2f(27, 85); glVertex2f(27, 92); glVertex2f(9, 92); glEnd();
    glPopMatrix();
}
// w=26 h=67
void child(float tx, float ty, float r, float g, float b)
{
    glPushMatrix(); glTranslatef(tx, ty, 0);
    glColor3f(0.30f, 0.20f, 0.10f);
    glBegin(GL_QUADS);
        glVertex2f(7, 0); glVertex2f(12, 0); glVertex2f(12, 24); glVertex2f(7, 24); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(14, 0); glVertex2f(19, 0); glVertex2f(19, 24); glVertex2f(14, 24); glEnd();
    glColor3f(0.10f, 0.10f, 0.10f);
    glBegin(GL_QUADS);
        glVertex2f(5, 0); glVertex2f(12, 0); glVertex2f(12, 3); glVertex2f(5, 3); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(14, 0); glVertex2f(21, 0); glVertex2f(21, 3); glVertex2f(14, 3); glEnd();
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
        glVertex2f(4, 24); glVertex2f(22, 24); glVertex2f(22, 50); glVertex2f(4, 50); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(0, 24); glVertex2f(4, 24); glVertex2f(4, 48); glVertex2f(0, 48); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(22, 24); glVertex2f(26, 24); glVertex2f(26, 48); glVertex2f(22, 48); glEnd();
    circle(0.96f, 0.80f, 0.65f, 8, 13, 58);
    glColor3f(0.45f, 0.25f, 0.10f);
    glBegin(GL_QUADS);
        glVertex2f(6, 62); glVertex2f(20, 62); glVertex2f(20, 67); glVertex2f(6, 67); glEnd();
    glPopMatrix();
}
// w=73 h=44
void dog(float tx, float ty)
{
    glPushMatrix(); glTranslatef(tx, ty, 0);
    glColor3f(0.60f, 0.40f, 0.20f);
    glBegin(GL_QUADS);
        glVertex2f(8, 10); glVertex2f(50, 10); glVertex2f(50, 28); glVertex2f(8, 28); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(50, 18); glVertex2f(65, 18); glVertex2f(65, 36); glVertex2f(50, 36); glEnd();
    glColor3f(0.40f, 0.25f, 0.10f);
    glBegin(GL_TRIANGLES);
        glVertex2f(52, 36); glVertex2f(60, 36); glVertex2f(56, 44); glEnd();
    glColor3f(0.50f, 0.32f, 0.15f);
    glBegin(GL_QUADS);
        glVertex2f(65, 20); glVertex2f(73, 20); glVertex2f(73, 28); glVertex2f(65, 28); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(12, 0); glVertex2f(18, 0); glVertex2f(18, 12); glVertex2f(12, 12); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(23, 0); glVertex2f(29, 0); glVertex2f(29, 12); glVertex2f(23, 12); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(34, 0); glVertex2f(40, 0); glVertex2f(40, 12); glVertex2f(34, 12); glEnd();
    glBegin(GL_QUADS);
        glVertex2f(43, 0); glVertex2f(49, 0); glVertex2f(49, 12); glVertex2f(43, 12); glEnd();
    glColor3f(0.60f, 0.40f, 0.20f);
    glBegin(GL_QUADS);
        glVertex2f(2, 22); glVertex2f(8, 22); glVertex2f(8, 32); glVertex2f(0, 32); glEnd();
    glColor3f(0, 0, 0);
    glBegin(GL_QUADS);
        glVertex2f(58, 28); glVertex2f(61, 28); glVertex2f(61, 31); glVertex2f(58, 31); glEnd();
    glPopMatrix();
}

// w=43 h=22 (with 0.55 scale)
void cow(float tx, float ty, float flip)
{
    glPushMatrix(); glTranslatef(tx, ty, 0);
    glScalef(0.55f, 0.55f, 1.0f); //originally plotted too big , scaled it down
    if (flip < 0) glTranslatef(78, 0, 0); //for variation
    glScalef(flip, 1.0f, 1.0f);
    glColor3f(0.30f, 0.25f, 0.20f);
    glBegin(GL_QUADS); glVertex2f(10,0); glVertex2f(16,0); glVertex2f(16,14); glVertex2f(10,14); glEnd();
    glBegin(GL_QUADS); glVertex2f(22,0); glVertex2f(28,0); glVertex2f(28,14); glVertex2f(22,14); glEnd();
    glBegin(GL_QUADS); glVertex2f(38,0); glVertex2f(44,0); glVertex2f(44,14); glVertex2f(38,14); glEnd();
    glBegin(GL_QUADS); glVertex2f(50,0); glVertex2f(56,0); glVertex2f(56,14); glVertex2f(50,14); glEnd();
    glColor3f(1,1,1);
    glBegin(GL_QUADS); glVertex2f(4,14); glVertex2f(62,14); glVertex2f(62,32); glVertex2f(4,32); glEnd();
    glColor3f(0.10f,0.10f,0.10f);
    glBegin(GL_QUADS); glVertex2f(10,18); glVertex2f(22,18); glVertex2f(22,28); glVertex2f(10,28); glEnd();
    glBegin(GL_QUADS); glVertex2f(38,22); glVertex2f(56,22); glVertex2f(56,30); glVertex2f(38,30); glEnd();
    glColor3f(1,1,1);
    glBegin(GL_QUADS); glVertex2f(62,20); glVertex2f(76,20); glVertex2f(76,34); glVertex2f(62,34); glEnd();
    glColor3f(1.0f,0.70f,0.70f);
    glBegin(GL_QUADS); glVertex2f(72,22); glVertex2f(78,22); glVertex2f(78,28); glVertex2f(72,28); glEnd();
    glColor3f(0.85f,0.85f,0.85f);
    glBegin(GL_TRIANGLES); glVertex2f(62,34); glVertex2f(68,34); glVertex2f(65,40); glEnd();
    glColor3f(0.60f,0.45f,0.20f);
    glBegin(GL_QUADS); glVertex2f(66,34); glVertex2f(68,34); glVertex2f(68,38); glVertex2f(66,38); glEnd();
    glColor3f(0,0,0);
    glBegin(GL_QUADS); glVertex2f(70,28); glVertex2f(72,28); glVertex2f(72,30); glVertex2f(70,30); glEnd();
    glColor3f(1,1,1);
    glBegin(GL_QUADS); glVertex2f(0,22); glVertex2f(4,22); glVertex2f(4,32); glVertex2f(0,32); glEnd();
    glPopMatrix();
}
// w=26 h=18 (with 0.55 scale)
void sheep(float tx, float ty, float flip)
{
    glPushMatrix(); glTranslatef(tx, ty, 0);
    glScalef(0.55f, 0.55f, 1.0f);
    if (flip < 0) glTranslatef(48, 0, 0);
    glScalef(flip, 1.0f, 1.0f);
    glColor3f(0.15f,0.15f,0.15f);
    glBegin(GL_QUADS); glVertex2f(1,0); glVertex2f(5,0); glVertex2f(5,12); glVertex2f(1,12); glEnd();
    glBegin(GL_QUADS); glVertex2f(11,0); glVertex2f(15,0); glVertex2f(15,12); glVertex2f(11,12); glEnd();
    glBegin(GL_QUADS); glVertex2f(21,0); glVertex2f(25,0); glVertex2f(25,12); glVertex2f(21,12); glEnd();
    glBegin(GL_QUADS); glVertex2f(31,0); glVertex2f(35,0); glVertex2f(35,12); glVertex2f(31,12); glEnd();
    circle(1.0f,1.0f,1.0f, 11,  0, 18);
    circle(1.0f,1.0f,1.0f, 12, 12, 20);
    circle(0.95f,0.95f,0.95f, 12, 24, 18);
    circle(1.0f,1.0f,1.0f, 11, 34, 18);
    circle(0.98f,0.98f,0.98f, 10, 18, 26);
    circle(1.0f,1.0f,1.0f, 9,    6, 26);
    circle(0.98f,0.98f,0.98f, 9, 28, 26);
    glColor3f(0.20f,0.20f,0.20f);
    glBegin(GL_QUADS); glVertex2f(36,16); glVertex2f(48,16); glVertex2f(48,28); glVertex2f(36,28); glEnd();
    glBegin(GL_TRIANGLES); glVertex2f(38,28); glVertex2f(43,28); glVertex2f(40,32); glEnd();
    glColor3f(1,1,1);
    glBegin(GL_QUADS); glVertex2f(43,22); glVertex2f(45,22); glVertex2f(45,24); glVertex2f(43,24); glEnd();
    glPopMatrix();
}

void dirtPath(float ty)
{
    if (isRaining && scene == 2) glColor3f(0.15f, 0.10f, 0.05f); //little darker
    else if (isDay)              glColor3f(0.55f, 0.40f, 0.22f);
    else                         glColor3f(0.20f, 0.14f, 0.06f);
    glBegin(GL_QUADS);
        glVertex2f(   0, ty - 6); glVertex2f(1400, ty - 6);  //movinf around vertically,
        glVertex2f(1400, ty + 6); glVertex2f(   0, ty + 6);
    glEnd();
}

void river1()
{
    if (isDay) glColor3f(0.39f, 0.58f, 0.93f);
    else       glColor3f(0.08f, 0.20f, 0.42f);
    glBegin(GL_QUADS);
        glVertex2f(   0, 220); glVertex2f(1400, 220);
        glVertex2f(1400, 360); glVertex2f(   0, 360);
    glEnd();
    if (isDay) glColor3f(0.65f, 0.80f, 1.00f);
    else       glColor3f(0.20f, 0.35f, 0.60f);
    for (int y = 240; y < 360; y += 22) {
        glBegin(GL_LINE_STRIP); //keeps connecting one after another , no breka
        for (int x = 0; x <= 1400; x += 40) {
            glVertex2f(x, y); glVertex2f(x + 20, y + 5);
        }
        glEnd();
    }
}
void nearLand1()
{
    if (isDay) glColor3f(0.20f, 0.65f, 0.20f);
    else       glColor3f(0.05f, 0.22f, 0.08f);
    glBegin(GL_QUADS);
        glVertex2f(   0, 120); glVertex2f(1400, 120);
        glVertex2f(1400, 220); glVertex2f(   0, 220);
    glEnd();
}
void road1()
{
    glColor3f(0.25f, 0.25f, 0.25f);
    glBegin(GL_QUADS);
        glVertex2f(   0,   0); glVertex2f(1400,   0);
        glVertex2f(1400, 120); glVertex2f(   0, 120);
    glEnd();
    glColor3f(1, 1, 1);
    for (int x = 20; x < 1400; x += 80) {
        glBegin(GL_QUADS);
            glVertex2f(x, 55); glVertex2f(x + 40, 55);
            glVertex2f(x + 40, 62); glVertex2f(x, 62);
        glEnd();
    }
}

void scene1Content() //will move around objects using translation parameter
{
    sky();
    mountains();
    farShore();
    windmill(135, 378);
    windmill(455, 378);
    windmill(775, 378);
    windmill(1095, 378);

    river1();
    boat(1172, 348);

    nearLand1();
    tree (16, 210);
    hut02(66, 176);
    tree (271, 185);
    hut01(340, 154);
    tree (556, 175);
    hut03(626, 164);
    tree (976, 220);
    adult(1082, 210, 0.20f, 0.50f, 0.85f);
    child(1157, 205, 1.00f, 0.60f, 0.20f);
    adult(1212, 215, 0.85f, 0.30f, 0.40f);
    dog  (230, 170);

    road1();

    lampPost(  69, 120);
    lampPost( 349, 120);
    lampPost( 849, 120);
    lampPost(1249, 120);

    car(0, 8, -1.0f);
}

void river2() //for scene 2,, river larger
{
    if (isRaining)  glColor3f(0.10f, 0.18f, 0.35f);
    else if (isDay) glColor3f(0.35f, 0.55f, 0.90f);
    else            glColor3f(0.06f, 0.18f, 0.40f);
    glBegin(GL_QUADS);
        glVertex2f(   0,   0); glVertex2f(1400,   0);
        glVertex2f(1400, 325); glVertex2f(   0, 325);
    glEnd();
    if (isRaining)  glColor3f(0.25f, 0.30f, 0.45f);
    else if (isDay) glColor3f(0.62f, 0.78f, 1.00f);
    else            glColor3f(0.20f, 0.35f, 0.58f);
    for (int y = 30; y < 320; y += 28) {
        glBegin(GL_LINE_STRIP);
        for (int x = 0; x <= 1400; x += 40) {
            glVertex2f(x, y); glVertex2f(x + 20, y + 5);
        }
        glEnd();
    }
}


void bridgeStructure()
{
    int px[] = { 120, 360, 600, 840, 1080, 1320 };
    for (int i = 0; i < 6; i++) {
        if (isRaining) glColor3f(0.35f, 0.35f, 0.38f);
        else           glColor3f(0.55f, 0.55f, 0.58f);
        glBegin(GL_QUADS);
            glVertex2f(px[i] - 8,  90); glVertex2f(px[i] + 8,  90);
            glVertex2f(px[i] + 8, 205); glVertex2f(px[i] - 8, 205);
        glEnd();
        if (isRaining) glColor3f(0.28f, 0.28f, 0.32f);
        else           glColor3f(0.48f, 0.48f, 0.52f);
        glBegin(GL_QUADS);
            glVertex2f(px[i] - 14, 70); glVertex2f(px[i] + 14, 70);
            glVertex2f(px[i] + 14, 92); glVertex2f(px[i] - 14, 92);
        glEnd();
    }
    if (isRaining) glColor3f(0.15f, 0.15f, 0.18f);
    else           glColor3f(0.28f, 0.28f, 0.28f);
    glBegin(GL_QUADS);
        glVertex2f(   0, 205); glVertex2f(1400, 205);
        glVertex2f(1400, 285); glVertex2f(   0, 285);
    glEnd();
    glColor3f(1.0f, 0.85f, 0.0f);
    for (int x = 5; x < 1400; x += 80) {
        glBegin(GL_QUADS);
            glVertex2f(x,      242); glVertex2f(x + 40, 242);
            glVertex2f(x + 40, 248); glVertex2f(x,      248);
        glEnd();
    }
}
void bridgeFarRailing()
{
    if (isRaining) glColor3f(0.35f, 0.35f, 0.40f);
    else           glColor3f(0.60f, 0.60f, 0.65f);
    for (int x = 15; x < 1400; x += 38) {
        glBegin(GL_QUADS);
            glVertex2f(x - 2, 285); glVertex2f(x + 2, 285);
            glVertex2f(x + 2, 297); glVertex2f(x - 2, 297);
        glEnd();
    }
    glBegin(GL_QUADS);
        glVertex2f(   0, 295); glVertex2f(1400, 295);
        glVertex2f(1400, 300); glVertex2f(   0, 300);
    glEnd();
}
void bridgeNearRailing()
{
    if (isRaining) glColor3f(0.35f, 0.35f, 0.40f);
    else           glColor3f(0.60f, 0.60f, 0.65f);
    for (int x = 15; x < 1400; x += 38) {
        glBegin(GL_QUADS);
            glVertex2f(x - 2, 205); glVertex2f(x + 2, 205);
            glVertex2f(x + 2, 228); glVertex2f(x - 2, 228);
        glEnd();
    }
    glBegin(GL_QUADS);
        glVertex2f(   0, 226); glVertex2f(1400, 226);
        glVertex2f(1400, 231); glVertex2f(   0, 231);
    glEnd();
}
void scene2Field()
{
    dirtPath(361);
    smallTree(  97, 370);
    smallTree( 367, 372);
    smallTree( 687, 368);
    smallTree( 987, 372);
    smallTree(1277, 370);

    cow  ( 122, 362,  1.0f);
    sheep( 444, 375, -1.0f);
    cow  ( 728, 372, -1.0f);
    sheep(1124, 375,  1.0f);

    lighthouse(1160, 333);
}

void scene2Content()
{
    if (isRaining) skyRain();
    else           skyScene2Clear();

    mountains();
    farShore2();
    scene2Field();
    river2();

    boat2(1400, 125);
    // small boat now spawns low (close to viewer). P key lifts it up toward the shore.
    boatSmall(0, 300);

    bridgeStructure();
    bridgeFarRailing();

    lampPost( 169, 285);
    lampPost( 549, 285);
    lampPost( 849, 285);
    lampPost(1249, 285);

    // truck flip = 1.0f (no mirror) so it faces the OPPOSITE direction from the car.
    // the car uses flip=-1 and faces right; the truck'
        truck(1400, 259, 1.0f);
    car(0, 219, -1.0f);

    lampPost( 319, 205);
    lampPost( 699, 205);
    lampPost(1099, 205);

    bridgeNearRailing();

    ship(0, 29);

    if (isRaining) rainDrops();
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();
    if (scene == 1) scene1Content();
    else            scene2Content();
    //grid();
    glutSwapBuffers();
}

// car: tx=0, L->R, W=224
// reset when leading (left) edge passes right edge of screen, back to -W
void updateCar(int a)
{
    car_ += carSpeed;
    if (car_ > 1400) car_ = -224;
    glutPostRedisplay();
    glutTimerFunc(20, updateCar, 0);
}

// truck: tx=1400, R->L, W=237
// reset when right edge of object passes left edge of screen, back to 0
void updateTruck(int a)
{
    if (!truckStopped) {
        truck_ -= truckSpeed;
        if (truck_ < -(1400 + 237)) truck_ = 0;
    }
    glutPostRedisplay();
    glutTimerFunc(20, updateTruck, 0);
}

// ship: tx=0, L->R, W=408 (after 1.2 scale)
void updateShip(int a)
{
    ship_ += shipSpeed;
    if (ship_ > 1400) ship_ = -408;
    glutPostRedisplay();
    glutTimerFunc(20, updateShip, 0);
}

// boat2: tx=1400, R->L, W=176
void updateBoat2(int a)
{
    boat2_ -= boat2Speed;
    if (boat2_ < -(1400 + 176)) boat2_ = 0;
    glutPostRedisplay();
    glutTimerFunc(20, updateBoat2, 0);
}

// boatSmall: tx=0, L->R, W=100
// horizontal drift halts once the boat clashes with the far shore (boatSmallY at max).
void updateBoatSmall(int a)
{
    if (boatSmallY < boatSmallYMax) {        // not yet at shore — keep drifting
        boatSmall_ += boatSmallSpeed;
        if (boatSmall_ > 1400) boatSmall_ = -100;
    }
    glutPostRedisplay();
    glutTimerFunc(20, updateBoatSmall, 0);
}

// reset condition,, baseX + offset + 130 < 0   ->   offset < -(baseX + 130)
// reset value:     1400 - baseX               (puts the cloud just off the right edge)
// each cloud resets independently, only when it's off-screen, so nothing ever pops.

void updateCloud1(int a)
{
    cloud1_ -= cloud1Speed;
    if (cloud1_ < -(245 + 130)) cloud1_ = 1400 - 245;
    glutPostRedisplay();
    glutTimerFunc(20, updateCloud1, 0);
}
void updateCloud2(int a)
{
    cloud2_ -= cloud2Speed;
    if (cloud2_ < -(705 + 130)) cloud2_ = 1400 - 705;
    glutPostRedisplay();
    glutTimerFunc(20, updateCloud2, 0);
}
void updateCloud3(int a)
{
    cloud3_ -= cloud3Speed;
    if (cloud3_ < -(965 + 130)) cloud3_ = 1400 - 965;
    glutPostRedisplay();
    glutTimerFunc(20, updateCloud3, 0);
}
void updateCloud4(int a)
{
    cloud4_ -= cloud4Speed;
    if (cloud4_ < -(1100 + 130)) cloud4_ = 1400 - 1100;
    glutPostRedisplay();
    glutTimerFunc(20, updateCloud4, 0);
}

void updateAngle(int a)
{
    angle1 += 2.0f;
    if (angle1 >= 360) angle1 = 0;
    glutPostRedisplay();
    glutTimerFunc(20, updateAngle, 0);
}

void updateProp(int a)
{ if(rota){
    propAngle += propSpeed;
    if (propAngle >= 360) propAngle = 0;
    glutPostRedisplay();
    glutTimerFunc(20, updateProp, 0);
}
}

void updateBeacon(int a)
{
    static float t = 0;
    t += 0.1f;
    beaconScale = 1.0f + 0.4f * sin(t); //will oscillate between 1 to -1
    glutPostRedisplay();
    glutTimerFunc(20, updateBeacon, 0);
}

void updateRain(int a)
{
    if (isRaining) {
        rain_ += rainSpeed;
        if (rain_ >= 700) rain_ = 0;
    }
    glutPostRedisplay();
    glutTimerFunc(20, updateRain, 0);
}

void updateBoat(int v)
{
    if (boatMove) {
        if (boatDir == -1) {
            boatX     -= 1.4f;
            boatY     -= 1.2f;
            boatScale += 0.009f;
            if (boatY <= -120) boatDir = 1;
        } else {
            boatX     += 1.4f;
            boatY     += 1.2f;
            boatScale -= 0.009f;
            if (boatY >= 0) { boatX = 0; boatY = 0; boatDir = -1; }
        }
        if (boatScale < 0.4f) boatScale = 0.4f;
        if (boatScale > 1.6f) boatScale = 1.6f;
    }
    glutPostRedisplay();
    glutTimerFunc(20, updateBoat, 0);
}

void keyboard(unsigned char key, int x, int y)
{
    if (key == 's' || key == 'S') {
        if (isDay) scene = (scene == 1) ? 2 : 1;
    }

    if ((key == 'd' || key == 'D') && scene == 1) isDay = !isDay;
    if ((key == 'f' || key == 'F') && scene == 1 && !isDay) halfMoon = !halfMoon;
    if ((key == 'r' || key == 'R') && scene == 2) isRaining = !isRaining;

    // P = lift the small boat upward (scene 2 only). clamps at the far shore.
    if ((key == 'p' || key == 'P') && scene == 2) {
        boatSmallY += boatSmallStep;
        if (boatSmallY > boatSmallYMax) boatSmallY = boatSmallYMax;
    }

    if (key == 'i' || key == 'I') carSpeed += 1.0f;
    if (key == 'k' || key == 'K') carSpeed -= 1.0f;
    if (carSpeed > 20) carSpeed = 20.0f;
    if (carSpeed < 0)  carSpeed = 0.0f;

    if (key == '1') truckSpeed += 1.0f;
    if (key == '2') truckSpeed -= 1.0f;
    if (truckSpeed > 20) truckSpeed = 20.0f;
    if (truckSpeed < 0)  truckSpeed = 0.0f;

    if (key == '3') shipSpeed += 1.0f;
    if (key == '4') shipSpeed -= 1.0f;
    if (shipSpeed > 20) shipSpeed = 20.0f;
    if (shipSpeed < 0)  {
            shipSpeed = 0.0f;
            rota=false;
    }

    glutPostRedisplay();
}

// mouse hit-test for truck:
//
// the truck is now drawn with truck(950, 259, 1.0f) & flip = 1 ,so no mirror,
// so the geometry just sits at world coordinates:
//     X in [tx + truck_, tx + truck_ + 237] = [950 + truck_, 1187 + truck_]
//     Y in [ty, ty + 78]                    = [259, 337]
// no extra math needed for the click test.
void mouse(int button, int state, int mx, int my)
{
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN)
    {
        float worldX = (float)mx;
        float worldY = 700.0f - (float)my;

        if (scene == 1) {
            // boat hit-test
            float boatLeft   = 1172 + boatX;
            float boatBottom = 348  + boatY;
            float boatRight  = boatLeft   + 176 * boatScale;
            float boatTop    = boatBottom +  50 * boatScale;
            if (worldX >= boatLeft  && worldX <= boatRight &&
                worldY >= boatBottom && worldY <= boatTop)
            {
                boatMove = !boatMove;
            }
        }
        else if (scene == 2) {
            // truck hit-test — tx=1400 now (not 950)
            float truckLeft   = 1400 + truck_;
            float truckBottom = 259;
            float truckRight  = truckLeft   + 237;
            float truckTop    = truckBottom +  78;
            if (worldX >= truckLeft  && worldX <= truckRight &&
                worldY >= truckBottom && worldY <= truckTop)
            {
                truckStopped = !truckStopped;
            }
        }
    }
    glutPostRedisplay();
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(1400, 700);
    glutCreateWindow("Town & Bridge");
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, 1400, 0, 700);
    glMatrixMode(GL_MODELVIEW);
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);

    glutTimerFunc(20, updateCar,       0);
    glutTimerFunc(20, updateTruck,     0);
    glutTimerFunc(20, updateShip,      0);
    glutTimerFunc(20, updateBoat2,     0);
    glutTimerFunc(20, updateBoatSmall, 0);
    glutTimerFunc(20, updateCloud1,    0);
    glutTimerFunc(20, updateCloud2,    0);
    glutTimerFunc(20, updateCloud3,    0);
    glutTimerFunc(20, updateCloud4,    0);
    glutTimerFunc(20, updateAngle,     0);
    glutTimerFunc(20, updateProp,      0);
    glutTimerFunc(20, updateBeacon,    0);
    glutTimerFunc(20, updateRain,      0);
    glutTimerFunc(20, updateBoat,      0);

    glutMainLoop();
    return 0;
}
