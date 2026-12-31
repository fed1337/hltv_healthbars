#include "pch.h"
#include "drawing.h"

// C&P
// posted by sp0rky here:
// http://www.gamedeception.net/threads/6711-fillrgba

void FillRgba(int x, int y, int w, int h, UCHAR r, UCHAR g, UCHAR b, UCHAR a) {
    const auto fx = static_cast<GLfloat>(x);
    const auto fy = static_cast<GLfloat>(y);
    const auto fw = static_cast<GLfloat>(w);
    const auto fh = static_cast<GLfloat>(h);

    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_TEXTURE_2D);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4ub(r, g, b, a);
    glBegin(GL_QUADS);
    glVertex2f(fx, fy);
    glVertex2f(fx + fw, fy);
    glVertex2f(fx + fw, fy + fh);
    glVertex2f(fx, fy + fh);
    glEnd();
    glDisable(GL_BLEND);

    glPopMatrix();
    glEnable(GL_TEXTURE_2D);
}

void DrawBox(int x, int y, int w, int h, int thickness, UCHAR r, UCHAR g, UCHAR b, UCHAR a) {
    const auto fx = static_cast<GLfloat>(x);
    const auto fy = static_cast<GLfloat>(y);
    const auto fw = static_cast<GLfloat>(w);
    const auto fh = static_cast<GLfloat>(h);
    const auto ft = static_cast<GLfloat>(thickness);

    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_TEXTURE_2D);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4ub(r, g, b, a);
    glLineWidth(static_cast<GLfloat>(thickness));
    glBegin(GL_LINES);
    glVertex2f(fx - ft, fy - ft);
    glVertex2f(fx + fw, fy - ft);

    glVertex2f(fx + fw + ft, fy - ft);
    glVertex2f(fx + fw + ft, fy + fh + ft);

    glVertex2f(fx + fw, fy + fh);
    glVertex2f(fx - ft, fy + fh);

    glVertex2f(fx, fy + fh);
    glVertex2f(fx, fy);
    glEnd();
    glDisable(GL_BLEND);

    glPopMatrix();
    glEnable(GL_TEXTURE_2D);
}
