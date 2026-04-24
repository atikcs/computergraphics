#include <GL/glut.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <time.h>

#define WIN_W  960
#define WIN_H  540
#define SCENERY_LOOP 120.0f
#define HORIZON_Y  6.5f
#define MAX_BOATS 5
#define MAX_RAIN 700
#define MAX_OBS 80

typedef enum { MENU_STATE, RUN_STATE, PAUSE_STATE, OVER_STATE } GameState;
static GameState gState = MENU_STATE;
static float policeGap = 20.0f;

static int policeActive = 0;
static float policeTimer = 0.0f;

static int policeStunned = 0;
static float policeStunTimer = 0.0f;


static int lastMs = 0;
static float gTime = 0.0f;
static float dt = 0.0f;

static int keyW=0,keyA=0,keyS=0,keyD=0;


static float roadHalfW = 6.0f;
static float laneClamp = 5.2f;

static float playerX = 0.0f;
static float playerZ = 0.0f;
static float playerSpeedX = 10.0f;

static float scrollSpeed = 14.0f;
static int score = 0;
static int level = 1;


static float policeX = 0.0f;
static float policeZ = -18.0f;
static float policeCatchDist = 2.4f;






int mouseX = 0, mouseY = 0;

typedef struct {
    float x, y, w, h;
    const char* label;
    int isHover;
} Button;

Button btnStart = {380, 320, 200, 45, "START GAME", 0};
Button btnRain  = {380, 260, 200, 45, "RAIN: ON", 0};
Button btnExit  = {380, 200, 200, 45, "EXIT", 0};

typedef struct {
    int active;
    float x, z;
    int kind;
} Obstacle;
static Obstacle obs[MAX_OBS];

static float spawnTimer = 0.0f;
static float spawnInterval = 0.9f;


typedef struct {
    float x, y, z;
    float vy;
} Raindrop;
static Raindrop rain[MAX_RAIN];
static int rainOn = 1;
static float rainAutoTimer = 0.0f;


static float wheelAngle = 0.0f;
static float sirenBlink = 0.0f;


static int isNight = 0;
static float forwardSpeed = 1.8f;
static float scoreAccumulate = 0.0f;


static float sunAngle = 45.0f;



typedef struct {
    float x, z;
    float speed;
    float bob;
    int type;
    float color[3];
} Boat;
static Boat boats[MAX_BOATS];
static float frandf(float a, float b){
    return a + (b-a) * ((float)rand()/(float)RAND_MAX);
}

static void drawText2D(float x, float y, const char* s, void* font){
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, WIN_W, 0, WIN_H);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glColor3f(1,1,1);
    glRasterPos2f(x,y);
    for(const char* p=s; *p; ++p) glutBitmapCharacter(font, *p);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
}

static void drawButton(Button* b){

    if(b->isHover){
        glColor3f(0.3f, 0.8f, 0.3f);
    } else {
        glColor3f(0.2f, 0.5f, 0.2f);
    }

    glBegin(GL_QUADS);
    glVertex2f(b->x, b->y);
    glVertex2f(b->x + b->w, b->y);
    glVertex2f(b->x + b->w, b->y + b->h);
    glVertex2f(b->x, b->y + b->h);
    glEnd();

    // Draw Button Border
    glColor3f(1.0f, 1.0f, 1.0f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(b->x, b->y);
    glVertex2f(b->x + b->w, b->y);
    glVertex2f(b->x + b->w, b->y + b->h);
    glVertex2f(b->x, b->y + b->h);
    glEnd();


    int len = 0;
    for(const char* p=b->label; *p; ++p) len++;
    float textX = b->x + (b->w - (len * 9)) / 2;
    float textY = b->y + (b->h / 2) - 5;


    glColor3f(1,1,1);
    glRasterPos2f(textX, textY);
    for(const char* p=b->label; *p; ++p) glutBitmapCharacter(GLUT_BITMAP_9_BY_15, *p);
}

static void box(float sx, float sy, float sz){
    glPushMatrix();
    glScalef(sx,sy,sz);
    glutSolidCube(1.0);
    glPopMatrix();
}

static void drawCloudTypeA(float x, float y, float z){
    glPushMatrix();
    glTranslatef(x, y, z);
    glutSolidSphere(2.5f, 16, 16);
    glTranslatef(2.8f, 0.3f, 0);
    glutSolidSphere(2.0f, 16, 16);
    glTranslatef(-1.4f, 1.0f, 0);
    glutSolidSphere(1.8f, 16, 16);
    glPopMatrix();
}

static void drawCloudTypeB(float x, float y, float z){
    glPushMatrix();
    glTranslatef(x, y, z);
    glutSolidSphere(2.0f, 16, 16);
    glTranslatef(1.5f, 1.5f, 0);
    glutSolidSphere(2.2f, 16, 16);
    glTranslatef(-1.5f, 1.2f, 0);
    glutSolidSphere(1.6f, 16, 16);
    glPopMatrix();
}

static void drawCloudTypeC(float x, float y, float z){
    glPushMatrix();
    glTranslatef(x, y, z);
    glutSolidSphere(1.8f, 16, 16);
    glTranslatef(2.0f, 0.4f, 0);
    glutSolidSphere(1.6f, 16, 16);
    glTranslatef(2.0f, -0.3f, 0);
    glutSolidSphere(1.4f, 16, 16);
    glPopMatrix();
}


static void drawWheel(float r, float w){
    // Tyre
    glColor3f(0.05f, 0.05f, 0.05f);
    glutSolidTorus(w * 0.45f, r, 20, 30);

    // Rim
    glColor3f(0.75f, 0.75f, 0.78f);
    glutSolidTorus(w * 0.20f, r * 0.65f, 16, 24);

    // Hub
    glColor3f(0.6f, 0.6f, 0.6f);
    glutSolidSphere(r * 0.18f, 16, 16);
}


static void initBoats(){
    for(int i = 0; i < MAX_BOATS; i++){
        boats[i].x = -18.0f + frandf(-8.0f, 8.0f);
        boats[i].z = frandf(-40.0f, 60.0f);
        boats[i].speed = frandf(0.5f, 1.5f);
        boats[i].bob = frandf(0.0f, 6.28f);
        boats[i].type = i % 3;

        // Assign colors based on boat type
        switch(boats[i].type){
            case 0: // Small boat - red/white
                boats[i].color[0] = 0.8f;
                boats[i].color[1] = 0.1f;
                boats[i].color[2] = 0.1f;
                break;
            case 1: // Sailboat - white with blue
                boats[i].color[0] = 0.9f;
                boats[i].color[1] = 0.9f;
                boats[i].color[2] = 0.95f;
                break;
            case 2: // Fishing boat - brown/yellow
                boats[i].color[0] = 0.6f;
                boats[i].color[1] = 0.4f;
                boats[i].color[2] = 0.2f;
                break;
        }
    }
}

static void initRain(){
    for(int i=0;i<MAX_RAIN;i++){
        rain[i].x = frandf(-25.0f, 25.0f);
        rain[i].y = frandf(3.0f, 24.0f);
        rain[i].z = frandf(-35.0f, 25.0f);
        rain[i].vy = frandf(18.0f, 32.0f);
    }
}

static void resetObstacles(){
    for(int i=0;i<MAX_OBS;i++) obs[i].active = 0;
}

static void spawnObstacle(){
    int idx = -1;
    for(int i=0;i<MAX_OBS;i++){
        if(!obs[i].active){ idx=i; break; }
    }
    if(idx < 0) return;

    obs[idx].active = 1;
    obs[idx].x = frandf(-laneClamp, laneClamp);
    obs[idx].z = frandf(22.0f, 60.0f);

    float r = frandf(0.0f, 1.0f);
    if(r < 0.4f) obs[idx].kind = 0;
    else if(r < 0.75f) obs[idx].kind = 1;
    else obs[idx].kind = 2;
}

static void applyLevelSettings(){
    if(level == 1){
        scrollSpeed = 14.0f;
        spawnInterval = 0.95f;
        policeCatchDist = 2.5f;
    } else if(level == 2){
        scrollSpeed = 18.0f;
        spawnInterval = 0.70f;
        policeCatchDist = 2.4f;
    } else {
        scrollSpeed = 23.0f;
        spawnInterval = 0.52f;
        policeCatchDist = 2.3f;
    }
}

static void resetGame(){
    gTime = 0.0f;
    score = 0;
    scoreAccumulate = 0.0f;
    level = 1;
    applyLevelSettings();

    playerX = 0.0f;
    playerZ = 0.0f;

    policeActive = 0;
    policeTimer = 0.0f;
    policeGap = 20.0f;
    policeZ = playerZ - policeGap;


    spawnTimer = 0.0f;
    resetObstacles();

    rainAutoTimer = 0.0f;
    initRain();

    wheelAngle = 0.0f;
    sirenBlink = 0.0f;
    isNight = 0;
    sunAngle = 45.0f;

    initBoats();
}

static void setupLighting(){
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);


    glEnable(GL_NORMALIZE);


    GLfloat amb[4], diff[4], spec[] = {0.18f, 0.18f, 0.18f, 1.0f};

    if(!isNight){

        float sunIntensity = 0.5f + 0.5f * sinf(sunAngle * 3.14159f / 180.0f);
        amb[0] = 0.15f + 0.1f * sunIntensity;
        amb[1] = 0.18f + 0.1f * sunIntensity;
        amb[2] = 0.22f + 0.1f * sunIntensity;
        amb[3] = 1.0f;

        diff[0] = 0.65f + 0.3f * sunIntensity;
        diff[1] = 0.68f + 0.3f * sunIntensity;
        diff[2] = 0.70f + 0.3f * sunIntensity;
        diff[3] = 1.0f;
    } else {

        amb[0] = 0.05f;
        amb[1] = 0.06f;
        amb[2] = 0.08f;
        amb[3] = 1.0f;

        diff[0] = 0.22f;
        diff[1] = 0.24f;
        diff[2] = 0.28f;
        diff[3] = 1.0f;
    }

    glLightfv(GL_LIGHT0, GL_AMBIENT, amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diff);
    glLightfv(GL_LIGHT0, GL_SPECULAR, spec);


    float lightX = 0.4f;
    float lightY = 0.5f + 0.5f * sinf(sunAngle * 3.14159f / 180.0f);
    float lightZ = 0.35f;
    GLfloat pos[]  = { lightX, lightY, lightZ, 0.0f }; // directional
    glLightfv(GL_LIGHT0, GL_POSITION, pos);

    glShadeModel(GL_SMOOTH);

    GLfloat matSpec[] = {0.15f,0.15f,0.15f,1};
    GLfloat shin[]    = {18.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpec);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shin);
}


static void drawSunMoon(){
    glDisable(GL_LIGHTING);

    if(!isNight){

        glPushMatrix();
        float sunX = 40.0f * cosf(sunAngle * 3.14159f / 180.0f);
        float sunY = 25.0f + 35.0f * sinf(sunAngle * 3.14159f / 180.0f);
        float sunZ = 150.0f;

        glTranslatef(sunX, sunY, sunZ);


        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glColor4f(1.0f, 0.9f, 0.5f, 0.15f);
        glutSolidSphere(12.0f, 32, 32);

        glColor4f(1.0f, 0.92f, 0.6f, 0.25f);
        glutSolidSphere(9.0f, 32, 32);

        glColor4f(1.0f, 0.95f, 0.7f, 0.4f);
        glutSolidSphere(6.0f, 32, 32);

        // Sun core
        glColor3f(1.0f, 0.98f, 0.8f);
        glutSolidSphere(4.0f, 32, 32);

        glDisable(GL_BLEND);
        glPopMatrix();

        // Sun rays
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(1.0f, 0.9f, 0.5f, 0.2f);
        glBegin(GL_TRIANGLES);
        for(int i = 0; i < 12; i++){
            float angle = i * 30.0f * 3.14159f / 180.0f;
            float dx1 = cosf(angle) * 15.0f;
            float dy1 = sinf(angle) * 15.0f;
            float dx2 = cosf(angle + 0.2f) * 20.0f;
            float dy2 = sinf(angle + 0.2f) * 20.0f;
            float dx3 = cosf(angle - 0.2f) * 20.0f;
            float dy3 = sinf(angle - 0.2f) * 20.0f;

            glVertex3f(sunX + dx1, sunY + dy1, sunZ);
            glVertex3f(sunX + dx2, sunY + dy2, sunZ);
            glVertex3f(sunX + dx3, sunY + dy3, sunZ);
        }
        glEnd();
        glDisable(GL_BLEND);
    }
    else {

        glPushMatrix();

        float moonAngle = sunAngle + 180.0f;

        float moonX = 35.0f * cosf(moonAngle * 3.14159f / 180.0f);
        float moonY = 25.0f + 35.0f * sinf(moonAngle * 3.14159f / 180.0f);
        float moonZ = 150.0f;

        glTranslatef(moonX, moonY, moonZ);

        // Moon glow
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.95f, 0.95f, 0.9f, 0.2f);
        glutSolidSphere(6.0f, 32, 32);
        glDisable(GL_BLEND);

        // Moon
        glColor3f(0.98f, 0.98f, 0.92f);
        glutSolidSphere(3.5f, 32, 32);

        // Moon craters
        glColor3f(0.88f, 0.88f, 0.85f);
        glPushMatrix(); glTranslatef(-0.8f, 0.5f, 1.0f); glutSolidSphere(0.5f, 16, 16); glPopMatrix();
        glPushMatrix(); glTranslatef(0.6f, -0.3f, 0.8f); glutSolidSphere(0.3f, 16, 16); glPopMatrix();
        glPushMatrix(); glTranslatef(0.0f, 0.7f, 0.5f);  glutSolidSphere(0.4f, 16, 16); glPopMatrix();
        glPopMatrix();

        // Twinkling stars
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glPointSize(2.0f);
        glBegin(GL_POINTS);
        for(int i = 0; i < 150; i++){
            float starX = frandf(-180.0f, 180.0f);
            float starY = frandf(20.0f, 120.0f);
            float starZ = frandf(140.0f, 160.0f);

            float twinkle = 0.7f + 0.3f * sinf(gTime * 3.0f + i * 0.5f);
            float brightness = frandf(0.6f, 1.0f) * twinkle;

            if(i % 3 == 0) glColor4f(0.9f * brightness, 0.95f * brightness, 1.0f * brightness, 0.9f);
            else           glColor4f(1.0f * brightness, 1.0f * brightness, 0.9f * brightness, 0.9f);

            glVertex3f(starX, starY, starZ);
        }
        glEnd();
        glDisable(GL_BLEND);
    }

    glEnable(GL_LIGHTING);
}
static void drawSky(){

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    // Draw sky
    glDisable(GL_LIGHTING);

    if(!isNight){
        // Beautiful day sky with gradient
        glBegin(GL_QUADS);

        // Top - deep sky blue
        glColor3f(0.1f, 0.3f, 0.8f);
        glVertex3f(-400.0f, 200.0f, 100.0f);
        glVertex3f(400.0f, 200.0f, 100.0f);

        // Upper middle - sky blue
        glColor3f(0.3f, 0.6f, 1.0f);
        glVertex3f(400.0f, 100.0f, 100.0f);
        glVertex3f(-400.0f, 100.0f, 100.0f);

        glColor3f(0.3f, 0.6f, 1.0f);
        glVertex3f(-400.0f, 100.0f, 100.0f);
        glVertex3f(400.0f, 100.0f, 100.0f);

        // Lower middle - light blue
        glColor3f(0.5f, 0.8f, 1.0f);
        glVertex3f(400.0f, 0.0f, 100.0f);
        glVertex3f(-400.0f, 0.0f, 100.0f);

        glColor3f(0.5f, 0.8f, 1.0f);
        glVertex3f(-400.0f, 0.0f, 100.0f);
        glVertex3f(400.0f, 0.0f, 100.0f);


        float sunPos = sinf(sunAngle * 3.14159f / 180.0f);
        if(sunPos > 0.3f){

            glColor3f(0.8f, 0.9f, 1.0f);
        } else if(sunPos > 0.0f){

            float intensity = 1.0f - (sunPos / 0.3f);
            glColor3f(0.9f, 0.7f + 0.2f * intensity, 0.5f + 0.3f * intensity);
        } else {

            glColor3f(0.6f, 0.5f, 0.8f);
        }
        glVertex3f(400.0f, -50.0f, 100.0f);
        glVertex3f(-400.0f, -50.0f, 100.0f);

        glEnd();
    } else {

        glBegin(GL_QUADS);

        // Top - deep space blue/black
        glColor3f(0.02f, 0.03f, 0.08f);
        glVertex3f(-400.0f, 200.0f, 100.0f);
        glVertex3f(400.0f, 200.0f, 100.0f);

        // Upper middle - dark blue
        glColor3f(0.05f, 0.06f, 0.12f);
        glVertex3f(400.0f, 100.0f, 100.0f);
        glVertex3f(-400.0f, 100.0f, 100.0f);

        glColor3f(0.05f, 0.06f, 0.12f);
        glVertex3f(-400.0f, 100.0f, 100.0f);
        glVertex3f(400.0f, 100.0f, 100.0f);

        // Lower middle - dark purple-blue
        glColor3f(0.08f, 0.09f, 0.15f);
        glVertex3f(400.0f, 0.0f, 100.0f);
        glVertex3f(-400.0f, 0.0f, 100.0f);

        glColor3f(0.08f, 0.09f, 0.15f);
        glVertex3f(-400.0f, 0.0f, 100.0f);
        glVertex3f(400.0f, 0.0f, 100.0f);

        // Horizon - lighter dark blue
        glColor3f(0.12f, 0.13f, 0.20f);
        glVertex3f(400.0f, -50.0f, 100.0f);
        glVertex3f(-400.0f, -50.0f, 100.0f);

        glEnd();
    }


    drawSunMoon();


    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float loopW = 300.0f;
    float cx1 = -150 + fmodf(gTime * 0.8f, loopW);
    float cx2 = -150 + fmodf(gTime * 0.6f, loopW);
    float cx3 = -150 + fmodf(gTime * 0.4f, loopW);
    float cx4 = -150 + fmodf(gTime * 1.0f, loopW);
    float cx5 = -150 + fmodf(gTime * 0.9f, loopW);

    if(!isNight){

        glColor4f(1.0f, 1.0f, 1.0f, 0.85f);
        drawCloudTypeA(cx1, 60.0f, 150.0f);

        glColor4f(0.98f, 0.98f, 1.0f, 0.8f);
        drawCloudTypeB(cx2, 75.0f, 145.0f);

        glColor4f(1.0f, 0.99f, 0.98f, 0.75f);
        drawCloudTypeC(cx3, 50.0f, 155.0f);


        glColor4f(0.95f, 0.96f, 1.0f, 0.7f);
        drawCloudTypeA(cx4, 85.0f, 140.0f);

        glColor4f(1.0f, 0.98f, 0.96f, 0.65f);
        drawCloudTypeB(cx5, 40.0f, 160.0f);
    } else {

        glColor4f(0.7f, 0.75f, 0.85f, 0.25f);
        drawCloudTypeA(cx1, 60.0f, 150.0f);

        glColor4f(0.75f, 0.78f, 0.9f, 0.2f);
        drawCloudTypeB(cx2, 75.0f, 145.0f);

        glColor4f(0.8f, 0.8f, 0.95f, 0.15f);
        drawCloudTypeC(cx3, 50.0f, 155.0f);
    }

    glDisable(GL_BLEND);


    glEnable(GL_LIGHTING);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

// ---------------- Draw Boats ----------------
static void drawSmallBoat(float x, float y, float z, float r, float g, float b){
    glPushMatrix();
    glTranslatef(x, y, z);

    // Boat hull
    glColor3f(r, g, b);
    glPushMatrix();
    glScalef(2.0f, 0.4f, 0.8f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Cabin
    glColor3f(r * 0.8f, g * 0.8f, b * 0.8f);
    glPushMatrix();
    glTranslatef(0.0f, 0.4f, 0.0f);
    glScalef(1.2f, 0.6f, 0.6f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Small chimney
    glColor3f(0.3f, 0.3f, 0.3f);
    glPushMatrix();
    glTranslatef(0.5f, 0.7f, 0.0f);
    glScalef(0.15f, 0.3f, 0.15f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Smoke (if day time)
    if(!isNight){
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.8f, 0.8f, 0.8f, 0.6f);
        glPushMatrix();
        glTranslatef(0.5f, 0.9f + sinf(gTime * 2.0f) * 0.1f, 0.0f);
        glutSolidSphere(0.1f, 8, 8);
        glTranslatef(0.0f, 0.15f, 0.0f);
        glutSolidSphere(0.08f, 8, 8);
        glPopMatrix();
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }

    glPopMatrix();
}

static void drawSailboat(float x, float y, float z){
    glPushMatrix();
    glTranslatef(x, y, z);

    // Boat hull
    glColor3f(0.95f, 0.95f, 0.97f);
    glPushMatrix();
    glScalef(2.5f, 0.3f, 0.6f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Mast
    glColor3f(0.7f, 0.6f, 0.4f);
    glPushMatrix();
    glTranslatef(0.0f, 1.0f, 0.0f);
    glScalef(0.05f, 2.0f, 0.05f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Sail (white)
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_TRIANGLES);
    // Main sail
    glVertex3f(0.0f, 2.0f, 0.0f);
    glVertex3f(0.0f, 0.5f, 0.0f);
    glVertex3f(1.2f, 0.5f, 0.0f);

    // Front sail
    glVertex3f(0.0f, 1.5f, 0.0f);
    glVertex3f(0.0f, 0.5f, 0.0f);
    glVertex3f(-1.0f, 0.5f, 0.0f);
    glEnd();
    glEnable(GL_LIGHTING);

    // Flag (red)
    glDisable(GL_LIGHTING);
    glColor3f(0.8f, 0.1f, 0.1f);
    glBegin(GL_QUADS);
    glVertex3f(0.0f, 2.05f, 0.0f);
    glVertex3f(0.3f, 2.05f, 0.0f);
    glVertex3f(0.3f, 1.8f, 0.0f);
    glVertex3f(0.0f, 1.8f, 0.0f);
    glEnd();
    glEnable(GL_LIGHTING);

    glPopMatrix();
}

static void drawFishingBoat(float x, float y, float z){
    glPushMatrix();
    glTranslatef(x, y, z);

    // Boat hull
    glColor3f(0.5f, 0.35f, 0.2f);
    glPushMatrix();
    glScalef(3.0f, 0.5f, 1.0f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Cabin (blue)
    glColor3f(0.2f, 0.3f, 0.6f);
    glPushMatrix();
    glTranslatef(-0.5f, 0.5f, 0.0f);
    glScalef(1.5f, 0.8f, 0.7f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Fishing net pole
    glColor3f(0.6f, 0.5f, 0.4f);
    glPushMatrix();
    glTranslatef(0.8f, 0.8f, 0.0f);
    glScalef(0.05f, 1.5f, 0.05f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Fishing net (if day time)
    if(!isNight){
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.9f, 0.9f, 0.8f, 0.4f);
        glBegin(GL_QUADS);
        glVertex3f(0.8f, 0.5f, 0.0f);
        glVertex3f(1.5f, 0.5f, 0.0f);
        glVertex3f(1.5f, -0.2f, 0.0f);
        glVertex3f(0.8f, -0.2f, 0.0f);
        glEnd();
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }

    // Navigation light red
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(-1.2f, 0.3f, 0.4f);
    glutSolidSphere(0.08f, 8, 8);
    glPopMatrix();

    // Navigation light green
    glColor3f(0.0f, 1.0f, 0.0f);
    glPushMatrix();
    glTranslatef(-1.2f, 0.3f, -0.4f);
    glutSolidSphere(0.08f, 8, 8);
    glPopMatrix();
    glEnable(GL_LIGHTING);

    glPopMatrix();
}

static void drawBoats(){
    for(int i = 0; i < MAX_BOATS; i++){
        // Calculate bobbing motion
        float bobY = sinf(gTime * 2.0f + boats[i].bob) * 0.1f;

        // Draw based on boat type
        switch(boats[i].type){
            case 0: // Small boat
                drawSmallBoat(boats[i].x, -0.02f + bobY, boats[i].z,
                             boats[i].color[0], boats[i].color[1], boats[i].color[2]);
                break;
            case 1: // Sailboat
                drawSailboat(boats[i].x, 0.0f + bobY, boats[i].z);
                break;
            case 2: // Fishing boat
                drawFishingBoat(boats[i].x, 0.05f + bobY, boats[i].z);
                break;
        }
    }
}


static void drawGround(){
    float yLake  = -0.05f;
    float yLand  = -0.05f;
    float yRoad  = -0.03f;
    float yLine  = -0.02f;


    glPushMatrix();
    glTranslatef(-18.0f, yLake, 30.0f);
    glScalef(30.0f, 0.02f, 80.0f);


    glBegin(GL_QUADS);
    for(int i = 0; i < 10; i++){
        for(int j = 0; j < 20; j++){
            float wave = 0.5f * sinf(gTime * 2.0f + i * 0.5f + j * 0.3f);
            float brightness = 0.70f + wave * 0.05f;

            // Water color changes with day/night
            if(!isNight){
                glColor3f(0.08f * brightness, 0.30f * brightness, 0.70f * brightness);
            } else {
                // Darker water at night
                glColor3f(0.05f * brightness, 0.15f * brightness, 0.35f * brightness);
            }

            float x1 = -0.5f + i * 0.1f;
            float x2 = -0.5f + (i+1) * 0.1f;
            float z1 = -0.5f + j * 0.05f;
            float z2 = -0.5f + (j+1) * 0.05f;

            glVertex3f(x1, wave * 0.01f, z1);
            glVertex3f(x2, wave * 0.01f, z1);
            glVertex3f(x2, wave * 0.01f, z2);
            glVertex3f(x1, wave * 0.01f, z2);
        }
    }
    glEnd();
    glPopMatrix();

    // Draw boats on the lake
    drawBoats();


    glColor3f(0.10f, 0.42f, 0.16f);
    glPushMatrix();
    glTranslatef(18.0f, yLand, 0.0f);
    glScalef(30.0f, 0.02f, 140.0f);
    glutSolidCube(1.0);
    glPopMatrix();


    glPushMatrix();
    glTranslatef(0.0f, yRoad, 0.0f);
    glScalef(roadHalfW*2.0f, 0.02f, 140.0f);


    glBegin(GL_QUADS);
    for(int i = 0; i < 5; i++){
        for(int j = 0; j < 40; j++){
            float x1 = -0.5f + i * 0.2f;
            float x2 = -0.5f + (i+1) * 0.2f;
            float z1 = -0.5f + j * 0.025f;
            float z2 = -0.5f + (j+1) * 0.025f;

            float noise = frandf(0.9f, 1.0f);
            glColor3f(0.18f * noise, 0.18f * noise, 0.18f * noise);

            glVertex3f(x1, 0.0f, z1);
            glVertex3f(x2, 0.0f, z1);
            glVertex3f(x2, 0.0f, z2);
            glVertex3f(x1, 0.0f, z2);
        }
    }
    glEnd();
    glPopMatrix();

    // Road borders with reflective material
    glColor3f(0.90f, 0.82f, 0.20f);
    glPushMatrix();
    glTranslatef(-roadHalfW-0.25f, yRoad+0.02f, 0.0f);
    glScalef(0.35f, 0.02f, 140.0f);
    glutSolidCube(1.0);
    glPopMatrix();

    glPushMatrix();
    glTranslatef( roadHalfW+0.25f, yRoad+0.02f, 0.0f);
    glScalef(0.35f, 0.02f, 140.0f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Center road dashes
    glColor3f(0.95f, 0.95f, 0.85f);
    for(float z=-60.0f; z<=60.0f; z+=6.0f){
        glPushMatrix();
        float zz = z + fmodf(gTime * scrollSpeed, 6.0f);
        glTranslatef(0.0f, yLine, zz);
        glScalef(0.25f, 0.02f, 2.2f);

        // Make dashes slightly reflective
        glBegin(GL_QUADS);
        glColor3f(1.0f, 1.0f, 0.95f);
        glVertex3f(-0.5f, 0.5f, -0.5f);
        glVertex3f(0.5f, 0.5f, -0.5f);
        glVertex3f(0.5f, 0.5f, 0.5f);
        glVertex3f(-0.5f, 0.5f, 0.5f);
        glEnd();

        // Rest of dash
        glColor3f(0.95f, 0.95f, 0.85f);
        glutSolidCube(1.0);
        glPopMatrix();
    }
}

// building
static void drawModernBuilding(float x, float z, float h, int style){
    glPushMatrix();
    glTranslatef(x, h*0.5f, z);


    switch(style % 3){
        case 0: // Glass office building
            glColor3f(0.35f, 0.45f, 0.55f);  // Blue-gray glass
            box(5.0f, h, 5.0f);

            // Glass windows grid
            glDisable(GL_LIGHTING);
            glColor3f(0.65f, 0.75f, 0.85f);
            for(int floor = 0; floor < 8; floor++){
                for(int col = 0; col < 4; col++){
                    glPushMatrix();
                    float yy = -h/2 + 1.5f + floor * (h/8.5f);
                    float xx = -2.0f + col * 1.33f;
                    glTranslatef(xx, yy, 2.51f);
                    glScalef(0.8f, 0.8f, 0.1f);
                    glutSolidCube(1.0);
                    glPopMatrix();
                }
            }
            break;

        case 1: // Concrete apartment building
            glColor3f(0.45f, 0.45f, 0.45f);  // Concrete color
            box(4.5f, h, 4.5f);

            // Balcony details
            glDisable(GL_LIGHTING);
            for(int floor = 0; floor < 6; floor++){
                float yy = -h/2 + 1.2f + floor * (h/6.5f);

                // Balcony floor
                glColor3f(0.35f, 0.35f, 0.35f);
                glPushMatrix();
                glTranslatef(0.0f, yy-0.2f, 1.8f);
                glScalef(4.0f, 0.1f, 0.8f);
                glutSolidCube(1.0);
                glPopMatrix();

                // Windows
                glColor3f(0.85f, 0.85f, 0.90f);
                for(int i = 0; i < 3; i++){
                    glPushMatrix();
                    float xx = -1.5f + i * 1.5f;
                    glTranslatef(xx, yy+0.2f, 2.26f);
                    glScalef(0.8f, 0.6f, 0.1f);
                    glutSolidCube(1.0);
                    glPopMatrix();
                }
            }
            break;

        case 2: // Brick building with roof
            glColor3f(0.55f, 0.35f, 0.25f);  // Brick color
            box(4.0f, h, 4.0f);

            // Brick pattern
            glDisable(GL_LIGHTING);
            glColor3f(0.50f, 0.30f, 0.20f);
            for(int row = 0; row < 10; row++){
                for(int col = 0; col < 8; col++){
                    glPushMatrix();
                    float yy = -h/2 + 0.5f + row * (h/10.0f);
                    float xx = -1.8f + col * 0.5f;
                    glTranslatef(xx, yy, 2.01f);
                    glScalef(0.4f, 0.15f, 0.05f);
                    glutSolidCube(1.0);
                    glPopMatrix();
                }
            }

            // Roof
            glEnable(GL_LIGHTING);
            glPushMatrix();
            glTranslatef(0.0f, h/2 + 0.5f, 0.0f);
            glColor3f(0.25f, 0.25f, 0.30f);
            glScalef(4.5f, 0.5f, 4.5f);
            glutSolidCube(1.0);
            glPopMatrix();

            // Windows
            glDisable(GL_LIGHTING);
            glColor3f(0.95f, 0.95f, 0.75f);
            for(int floor = 0; floor < 5; floor++){
                for(int i = 0; i < 2; i++){
                    glPushMatrix();
                    float yy = -h/2 + 1.5f + floor * (h/5.5f);
                    float xx = -1.0f + i * 2.0f;
                    glTranslatef(xx, yy, 2.01f);
                    glScalef(0.8f, 0.8f, 0.1f);
                    glutSolidCube(1.0);
                    glPopMatrix();
                }
            }
            break;
    }

    // Building entrance
    glColor3f(0.3f, 0.3f, 0.3f);
    glPushMatrix();
    glTranslatef(0.0f, -h/2 + 0.5f, 2.01f);
    glScalef(1.5f, 1.0f, 0.1f);
    glutSolidCube(1.0);
    glPopMatrix();

    glEnable(GL_LIGHTING);
    glPopMatrix();
}

static void drawTree(float x, float z){
    glPushMatrix();
    glTranslatef(x, 0.7f, z);

    // Tree trunk
    glColor3f(0.45f, 0.28f, 0.12f);
    for(int i = 0; i < 3; i++){
        glPushMatrix();
        glTranslatef(0.0f, i * 0.5f, 0.0f);
        glRotatef(i * 10.0f, 0, 1, 0);
        box(0.35f, 0.5f, 0.35f);
        glPopMatrix();
    }

    // Foliage layers
    for(int layer = 0; layer < 3; layer++){
        glPushMatrix();
        glTranslatef(0.0f, 1.5f + layer * 0.6f, 0.0f);
        float scale = 1.0f - layer * 0.2f;

        if(!isNight){
            glColor3f(0.10f + layer*0.05f, 0.55f - layer*0.1f, 0.18f - layer*0.03f);
        } else {
            glColor3f(0.08f + layer*0.03f, 0.35f - layer*0.08f, 0.12f - layer*0.02f);
        }

        glutSolidSphere(0.9f * scale, 14, 14);
        glPopMatrix();
    }

    glPopMatrix();
}

static void drawSideScenery(){
    float offset = fmodf(gTime * scrollSpeed, SCENERY_LOOP);

    for(int i = 0; i < 10; i++){
        float baseZ = -60.0f + i * 12.0f;
        float z = baseZ - offset;

        if(z < -70.0f)
            z += SCENERY_LOOP;

        // Modern buildings (right side)
        float height = 5.0f + (i % 4) * 3.0f;
        drawModernBuilding(14.5f, z, height, i);


        drawTree(10.5f, z + 2.5f);
        drawTree(11.5f, z - 3.5f);

        // street light
        if(isNight && i % 2 == 0){
            glDisable(GL_LIGHTING);
            glPushMatrix();
            glTranslatef(12.0f, 0.0f, z - 6.0f);

            // Lamp post
            glColor3f(0.3f, 0.3f, 0.3f);
            glPushMatrix();
            glTranslatef(0.0f, 3.0f, 0.0f);
            glScalef(0.1f, 6.0f, 0.1f);
            glutSolidCube(1.0);
            glPopMatrix();

            // Lamp
            glColor3f(1.0f, 1.0f, 0.8f);
            glPushMatrix();
            glTranslatef(0.0f, 6.0f, 0.0f);
            glutSolidSphere(0.3f, 8, 8);
            glPopMatrix();

            // Light glow
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glColor4f(1.0f, 1.0f, 0.7f, 0.3f);
            glPushMatrix();
            glTranslatef(0.0f, 6.0f, 0.0f);
            glutSolidSphere(1.5f, 8, 8);
            glPopMatrix();
            glDisable(GL_BLEND);

            glPopMatrix();
            glEnable(GL_LIGHTING);
        }
    }
}

static void drawCarPlayer(){
    glPushMatrix();
    glTranslatef(playerX, 0.55f, playerZ);


    if(isNight){

        glEnable(GL_LIGHT1);

        // Light color (warm yellow)
        GLfloat lightCol[] = {1.0f, 0.95f, 0.8f, 1.0f};
        GLfloat lightPos[] = {0.0f, 0.5f, 1.5f, 1.0f}; // Positioned at front of car
        GLfloat spotDir[]  = {0.0f, -0.1f, 1.0f};      // Pointing forward and slightly down

        glLightfv(GL_LIGHT1, GL_DIFFUSE, lightCol);
        glLightfv(GL_LIGHT1, GL_SPECULAR, lightCol);
        glLightfv(GL_LIGHT1, GL_POSITION, lightPos);
        glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, spotDir);


        glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 30.0f);    // Width of the beam
        glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 4.0f);   // Focus intensity


        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);

        glColor4f(1.0f, 1.0f, 0.8f, 0.15f); // Very transparent yellow

        // Draw Left Beam
        glBegin(GL_TRIANGLE_FAN);
            glVertex3f(-0.4f, 0.2f, 1.35f);
            glColor4f(1.0f, 1.0f, 0.8f, 0.0f);
            glVertex3f(-1.5f, -0.5f, 12.0f);
            glVertex3f( 0.5f, -0.5f, 12.0f);
            glVertex3f(-0.4f,  1.0f, 12.0f);
        glEnd();

        // Draw Right Beam
        glColor4f(1.0f, 1.0f, 0.8f, 0.15f);
        glBegin(GL_TRIANGLE_FAN);
            glVertex3f( 0.4f, 0.2f, 1.35f);
            glColor4f(1.0f, 1.0f, 0.8f, 0.0f);
            glVertex3f(-0.5f, -0.5f, 12.0f);
            glVertex3f( 1.5f, -0.5f, 12.0f);
            glVertex3f( 0.4f,  1.0f, 12.0f);
        glEnd();

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }
    else {

        glDisable(GL_LIGHT1);
    }


    // Body base
    glColor3f(0.12f, 0.40f, 0.95f);
    box(1.35f, 0.55f, 2.55f);

    // Side skirts
    glPushMatrix();
    glTranslatef(0.0f, -0.18f, 0.0f);
    glColor3f(0.10f, 0.30f, 0.80f);
    box(1.50f, 0.18f, 2.55f);
    glPopMatrix();

    // Cabin
    glPushMatrix();
    glTranslatef(0.0f, 0.45f, -0.15f);
    glColor3f(0.65f, 0.86f, 1.0f);
    box(0.95f, 0.45f, 1.25f);
    glPopMatrix();

    // Hood detail
    glPushMatrix();
    glTranslatef(0.0f, 0.18f, 0.95f);
    glColor3f(0.10f, 0.28f, 0.70f);
    box(0.75f, 0.12f, 0.65f);
    glPopMatrix();

    // Spoiler
    glPushMatrix();
    glTranslatef(0.0f, 0.55f, -1.25f);
    glColor3f(0.08f, 0.08f, 0.10f);
    box(0.95f, 0.08f, 0.25f);
    glPopMatrix();

    // Headlights
    glDisable(GL_LIGHTING);
    if(isNight){
        glColor3f(1.0f, 1.0f, 0.7f);  // Bright yellow bulb when On
    } else {
        glColor3f(0.9f, 0.9f, 0.9f);  // Dull white when Off
    }
    glBegin(GL_QUADS);
    glVertex3f(-0.55f, 0.10f, 1.30f);
    glVertex3f(-0.25f, 0.10f, 1.30f);
    glVertex3f(-0.25f, 0.25f, 1.30f);
    glVertex3f(-0.55f, 0.25f, 1.30f);

    glVertex3f(0.25f, 0.10f, 1.30f);
    glVertex3f(0.55f, 0.10f, 1.30f);
    glVertex3f(0.55f, 0.25f, 1.30f);
    glVertex3f(0.25f, 0.25f, 1.30f);
    glEnd();
    glEnable(GL_LIGHTING);

    // Wheels (4)
    float wx = 0.72f, wzF = 0.85f, wzB = -0.95f;
    float wy = -0.25f;

    // Front Left
    glPushMatrix(); glTranslatef(-wx, wy, wzF); glRotatef(90.0f, 0, 1, 0); drawWheel(0.35f, 0.12f); glPopMatrix();
    // Front Right
    glPushMatrix(); glTranslatef( wx, wy, wzF); glRotatef(90.0f, 0, 1, 0); drawWheel(0.35f, 0.12f); glPopMatrix();
    // Back Left
    glPushMatrix(); glTranslatef(-wx, wy, wzB); glRotatef(90.0f, 0, 1, 0); drawWheel(0.35f, 0.12f); glPopMatrix();
    // Back Right
    glPushMatrix(); glTranslatef( wx, wy, wzB); glRotatef(90.0f, 0, 1, 0); drawWheel(0.35f, 0.12f); glPopMatrix();

    glPopMatrix();
}

static void drawCarPolice(){
    glPushMatrix();
    glTranslatef(policeX, 0.55f, policeZ);

    // Body
    glColor3f(0.80f, 0.10f, 0.10f);
    box(1.35f, 0.55f, 2.55f);

    // Cabin
    glPushMatrix();
    glTranslatef(0.0f, 0.45f, -0.15f);
    glColor3f(0.75f, 0.88f, 1.0f);
    box(0.95f, 0.45f, 1.25f);
    glPopMatrix();

    // White stripe
    glDisable(GL_LIGHTING);
    glColor3f(0.95f, 0.95f, 0.95f);
    glBegin(GL_QUADS);
    glVertex3f(-0.68f, 0.15f, 0.90f);
    glVertex3f( 0.68f, 0.15f, 0.90f);
    glVertex3f( 0.68f, 0.28f,-1.10f);
    glVertex3f(-0.68f, 0.28f,-1.10f);
    glEnd();

    // Siren
    glPushMatrix();
    glTranslatef(0.0f, 0.78f, -0.35f);

    // base
    glColor3f(0.15f, 0.15f, 0.15f);
    glBegin(GL_QUADS);
    glVertex3f(-0.55f, 0.05f, 0.18f);
    glVertex3f( 0.55f, 0.05f, 0.18f);
    glVertex3f( 0.55f, 0.12f, 0.18f);
    glVertex3f(-0.55f, 0.12f, 0.18f);
    glEnd();

    float b = fmodf(sirenBlink, 1.0f);

    // left blue
    if(b < 0.5f) glColor3f(0.20f, 0.45f, 1.0f);
    else glColor3f(0.05f, 0.05f, 0.10f);
    glBegin(GL_QUADS);
    glVertex3f(-0.50f, 0.12f, 0.18f);
    glVertex3f(-0.10f, 0.12f, 0.18f);
    glVertex3f(-0.10f, 0.25f, 0.18f);
    glVertex3f(-0.50f, 0.25f, 0.18f);
    glEnd();

    // right red
    if(b >= 0.5f) glColor3f(1.0f, 0.25f, 0.25f);
    else glColor3f(0.10f, 0.05f, 0.05f);
    glBegin(GL_QUADS);
    glVertex3f(0.10f, 0.12f, 0.18f);
    glVertex3f(0.50f, 0.12f, 0.18f);
    glVertex3f(0.50f, 0.25f, 0.18f);
    glVertex3f(0.10f, 0.25f, 0.18f);
    glEnd();

    glPopMatrix();
    glEnable(GL_LIGHTING);

    // Wheels (4)
    float wx = 0.72f, wzF = 0.85f, wzB = -0.95f;
    float wy = -0.25f;

    // Front Left
    glPushMatrix();
    glTranslatef(-wx, wy, wzF);
    glRotatef(90.0f, 0, 1, 0);
    drawWheel(0.35f, 0.12f);
    glPopMatrix();

    // Front Right
    glPushMatrix();
    glTranslatef( wx, wy, wzF);
    glRotatef(90.0f, 0, 1, 0);
    drawWheel(0.35f, 0.12f);
    glPopMatrix();

    // Back Left
    glPushMatrix();
    glTranslatef(-wx, wy, wzB);
    glRotatef(90.0f, 0, 1, 0);
    drawWheel(0.35f, 0.12f);
    glPopMatrix();

    // Back Right
    glPushMatrix();
    glTranslatef( wx, wy, wzB);
    glRotatef(90.0f, 0, 1, 0);
    drawWheel(0.35f, 0.12f);
    glPopMatrix();

    glPopMatrix();
}


static void drawObstacleOne(const Obstacle* o){
    glPushMatrix();
    glTranslatef(o->x, 0.35f, o->z);

    if(o->kind == 0){
        glColor3f(0.95f, 0.52f, 0.10f);
        glRotatef(-90, 1,0,0);
        glutSolidCone(0.55, 1.0, 18, 6);
    } else if(o->kind == 1){
        glColor3f(0.92f, 0.82f, 0.20f);
        box(1.4f, 0.7f, 0.55f);
    } else {
        glColor3f(0.55f, 0.30f, 0.12f);
        box(1.0f, 0.75f, 1.0f);
    }
    glPopMatrix();
}

static void drawObstacles(){
    for(int i=0;i<MAX_OBS;i++){
        if(obs[i].active) drawObstacleOne(&obs[i]);
    }
}

static void drawRain(){
    if(!rainOn) return;

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    // Rain intensity varies with day/night
    if(isNight){
        glColor3f(0.7f, 0.75f, 0.9f);  // Blueish rain at night
    } else {
        glColor3f(0.85f, 0.90f, 1.0f);  // Bright rain during day
    }

    glBegin(GL_LINES);
    for(int i=0;i<MAX_RAIN;i++){
        glVertex3f(rain[i].x, rain[i].y, rain[i].z);
        glVertex3f(rain[i].x, rain[i].y + 0.8f, rain[i].z);
    }
    glEnd();
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
}


static int collideAABB(float ax,float az,float aw,float al, float bx,float bz,float bw,float bl){
    float aMinX = ax - aw*0.5f, aMaxX = ax + aw*0.5f;
    float aMinZ = az - al*0.5f, aMaxZ = az + al*0.5f;

    float bMinX = bx - bw*0.5f, bMaxX = bx + bw*0.5f;
    float bMinZ = bz - bl*0.5f, bMaxZ = bz + bl*0.5f;

    return (aMinX < bMaxX && aMaxX > bMinX && aMinZ < bMaxZ && aMaxZ > bMinZ);
}


static void updateLevel(){
    if(score < 900) level = 1;
    else if(score < 1600) level = 2;
    else level = 3;
    applyLevelSettings();
}

static void updatePlayer(){

    if(keyA) playerX += playerSpeedX * dt;  // A = moves RIGHT
    if(keyD) playerX -= playerSpeedX * dt;  // D = moves LEFT


    if(keyW) playerZ += 6.5f * dt;
    if(keyS) playerZ -= 6.5f * dt;

    if(playerZ > 4.0f)  playerZ = 4.0f;
    if(playerZ < -3.0f) playerZ = -3.0f;

    if(playerX > laneClamp) playerX = laneClamp;
    if(playerX < -laneClamp) playerX = -laneClamp;
}

static void updatePolice(){
    float targetGap = 3.5f;
    float hiddenGap = 20.0f;
    float approachSpeed = 20.0f;
    float retreatSpeed = 8.0f;

    if(policeActive == 1){

        policeTimer -= dt;


        if(policeGap > targetGap){
            policeGap -= approachSpeed * dt;
            if(policeGap < targetGap) policeGap = targetGap;
        }


        float wobble = sinf(gTime * 10.0f) * 0.2f;
        policeX = playerX + wobble;


        if(policeTimer <= 0.0f){
            policeActive = 0;
        }
    }
    else {



        if(policeGap < hiddenGap){
            policeGap += retreatSpeed * dt;
        }


        policeX += (playerX - policeX) * (2.0f * dt);
    }


    policeZ = playerZ - policeGap;
}



static void updateObstacles(){
    for(int i=0;i<MAX_OBS;i++){
        if(!obs[i].active) continue;
        obs[i].z -= scrollSpeed * dt;

        if(obs[i].z < -28.0f){
            obs[i].active = 0;
            score += 20;
        }
    }

    spawnTimer += dt;
    if(spawnTimer >= spawnInterval){
        spawnTimer = 0.0f;
        int extra = (level==1?1:(level==2?2:3));
        for(int k=0;k<extra;k++) spawnObstacle();
    }
}

static void updateRain(){

    if(!rainOn) return;

    for(int i=0;i<MAX_RAIN;i++){
        rain[i].y -= rain[i].vy * dt;
        rain[i].z -= scrollSpeed * dt * 0.25f;

        if(rain[i].y < 0.3f){
            rain[i].y = frandf(8.0f, 26.0f);
            rain[i].x = frandf(-25.0f, 25.0f);
            rain[i].z = frandf(-35.0f, 25.0f);
        }
        if(rain[i].z < -60.0f){
            rain[i].z = frandf(-10.0f, 25.0f);
        }
    }
}


static void updateBoats(){
    for(int i = 0; i < MAX_BOATS; i++){

        boats[i].z += boats[i].speed * dt;

        // Reset position if boat goes too far
        if(boats[i].z > 80.0f){
            boats[i].z = -40.0f;
            boats[i].x = -18.0f + frandf(-8.0f, 8.0f);
        }

        // Update bobbing animation
        boats[i].bob += dt;
        if(boats[i].bob > 6.28f) boats[i].bob -= 6.28f;
    }
}

static void checkCollisions(){
    for(int i=0;i<MAX_OBS;i++){
        if(!obs[i].active) continue;

        // Check Player vs Obstacle collision
        if(collideAABB(playerX, playerZ, 1.2f, 2.2f, obs[i].x, obs[i].z, 1.3f, 1.3f)){

             //strike 1
            if(policeActive == 0){

                policeActive = 1;
                policeTimer = 5.0f;

                obs[i].active = 0;
            }
            else {
                // strike 2
                gState = OVER_STATE;
                return;
            }

        }
    }
}

static void updateGame(){
    gTime += dt;

    // wheel + siren
    wheelAngle += (scrollSpeed * 22.0f) * dt;
    if(wheelAngle > 360.0f) wheelAngle -= 360.0f;
    sirenBlink += 1.6f * dt;

    // sun movement
    sunAngle += 10.0f * dt;
    if(sunAngle > 360.0f) sunAngle -= 360.0f;


    if(sunAngle >= 180.0f) {
        isNight = 1;
    } else {
        isNight = 0;
    }

    updateBoats();

    // score grows
    scoreAccumulate += 30.0f * dt;
    if(scoreAccumulate >= 1.0f){
        int inc = (int)scoreAccumulate;
        score += inc;
        scoreAccumulate -= inc;
    }

    updateLevel();
    updatePlayer();
    updatePolice();
    updateObstacles();
    updateRain();
    checkCollisions();
}

static void setupCamera(){
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (double)WIN_W/(double)WIN_H, 0.1, 220.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    float camX = playerX * 0.25f;
    float camY = 6.2f;
    float camZ = -14.0f;

    float lookX = playerX * 0.35f;
    float lookY = 1.2f;
    float lookZ = 12.0f;

    gluLookAt(camX, camY, camZ,
              lookX, lookY, lookZ,
              0,1,0);
}


static void drawScene(){
    // Draw sky first (background)
    drawSky();

    // Then draw everything else
    drawGround();
    drawSideScenery();
    drawObstacles();
    drawCarPolice();
    drawCarPlayer();
    drawRain();
}

static void display(){
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    setupLighting();
    setupCamera();
    drawScene();


    if(gState == MENU_STATE){
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_LIGHTING);
        glMatrixMode(GL_PROJECTION);
        glPushMatrix();
        glLoadIdentity();
        gluOrtho2D(0, WIN_W, 0, WIN_H);
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix();
        glLoadIdentity();


        drawText2D(360, 450, "SPEED RUSH", GLUT_BITMAP_TIMES_ROMAN_24);
        drawText2D(320, 420, "Drive the car safely,Avoid obstacles & Score max points ", GLUT_BITMAP_HELVETICA_18);


        if(rainOn) btnRain.label = "RAIN: ON";
        else       btnRain.label = "RAIN: OFF";


        drawButton(&btnStart);
        drawButton(&btnRain);
        drawButton(&btnExit);

        glPopMatrix();
        glMatrixMode(GL_PROJECTION);
        glPopMatrix();
        glMatrixMode(GL_MODELVIEW);
        glEnable(GL_LIGHTING);
        glEnable(GL_DEPTH_TEST);
    }
    else {

        char buf[200];
        sprintf(buf, "Score: %d    Level: %d    Rain: %s    Gap: %.1f    Mode: %s    Boats: %d",
                score, level, rainOn ? "ON":"OFF", policeGap, isNight ? "NIGHT" : "DAY", MAX_BOATS);
        drawText2D(20, 510, buf, GLUT_BITMAP_HELVETICA_18);

        if(gState == PAUSE_STATE){
            drawText2D(430, 500, "PAUSED", GLUT_BITMAP_HELVETICA_18);
        }
        if(gState == OVER_STATE){
            drawText2D(420, 440, "GAME OVER", GLUT_BITMAP_TIMES_ROMAN_24);
            drawText2D(360, 405, "Press R to Restart", GLUT_BITMAP_HELVETICA_18);
        }
    }

    glutSwapBuffers();
}


static int isMouseOver(Button* b, int mx, int my){
    return (mx >= b->x && mx <= (b->x + b->w) && my >= b->y && my <= (b->y + b->h));
}


static void onMouseClick(int button, int state, int x, int y){
    if(button == GLUT_LEFT_BUTTON && state == GLUT_DOWN){
        if(gState == MENU_STATE){
            int glY = WIN_H - y;

            if(isMouseOver(&btnStart, x, glY)){
                resetGame();
                gState = RUN_STATE;
            }

            else if(isMouseOver(&btnRain, x, glY)){
                rainOn = !rainOn; // Toggle Rain
            }

            else if(isMouseOver(&btnExit, x, glY)){
                exit(0);
            }
        }
    }
}


static void onMouseMove(int x, int y){
    mouseX = x;
    mouseY = WIN_H - y;

    if(gState == MENU_STATE){
        btnStart.isHover = isMouseOver(&btnStart, mouseX, mouseY);

        btnRain.isHover  = isMouseOver(&btnRain, mouseX, mouseY);
        // ---------------------------
        btnExit.isHover  = isMouseOver(&btnExit,  mouseX, mouseY);

        glutPostRedisplay();
    }
}

// time
static void tick(){
    int now = glutGet(GLUT_ELAPSED_TIME);
    if(lastMs == 0) lastMs = now;
    int delta = now - lastMs;
    lastMs = now;

    dt = (float)delta / 1000.0f;
    if(dt > 0.033f) dt = 0.033f;

    if(gState == RUN_STATE){
        updateGame();
    }
}

static void timerFunc(int v){
    (void)v;
    tick();
    glutPostRedisplay();
    glutTimerFunc(16, timerFunc, 0);
}

// input
static void keyDown(unsigned char k, int x, int y){
    (void)x; (void)y;

    if(k == 27) exit(0);

    if(gState == MENU_STATE){
        if(k == 13){
            resetGame();
            gState = RUN_STATE;
        }
        return;
    }

    if(k=='p' || k=='P'){
        if(gState == RUN_STATE) gState = PAUSE_STATE;
        else if(gState == PAUSE_STATE) gState = RUN_STATE;
        return;
    }

    if(k=='r' || k=='R'){
        if(gState == OVER_STATE){
            resetGame();
            gState = RUN_STATE;
        }
        return;
    }

    if(k=='t' || k=='T'){
        rainOn = !rainOn;
        return;
    }

    if(k=='w' || k=='W') keyW = 1;
    if(k=='a' || k=='A') keyA = 1;
    if(k=='s' || k=='S') keyS = 1;
    if(k=='d' || k=='D') keyD = 1;
}

static void keyUp(unsigned char k, int x, int y){
    (void)x; (void)y;

    if(k=='w' || k=='W') keyW = 0;
    if(k=='a' || k=='A') keyA = 0;
    if(k=='s' || k=='S') keyS = 0;
    if(k=='d' || k=='D') keyD = 0;
}




int main(int argc, char** argv){
    srand((unsigned int)time(NULL));

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WIN_W, WIN_H);
    glutCreateWindow("SPEED RUSH- 2D Car game");

     glClearColor(0.07f, 0.10f, 0.14f, 1.0f);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);


    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);


    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);

    setupLighting();
    resetGame();

    glutDisplayFunc(display);
    glutKeyboardFunc(keyDown);
    glutKeyboardUpFunc(keyUp);

    glutMouseFunc(onMouseClick);
    glutPassiveMotionFunc(onMouseMove);

    glutTimerFunc(16, timerFunc, 0);

    glutMainLoop();
    return 0;
}
