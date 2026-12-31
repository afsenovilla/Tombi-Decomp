#!/usr/bin/env python3
"""The PC launcher's look, as the game's Select menu: stone behind, plank tabs, cream windows, a plank bar with Tombi's
face and the leaf Play button. The pictures come from launcher_skin.py (the player's disc, or drawn by its code), the fonts
from save_editor_assets/fonts (Luckiest Guy for titles, tabs and Play; Nunito for the rest)."""
import os, sys

from PySide6.QtCore import Qt, QPoint, QPointF, QRect, QRectF, QSize
from PySide6.QtGui import QColor, QFont, QFontDatabase, QFontMetricsF, QImage, QPainter, QPainterPath, QPen, QPixmap
from PySide6.QtWidgets import QCheckBox, QFrame, QLayout, QPushButton, QSizePolicy, QWidget

import launcher_skin as LS

FONTS = os.path.join(getattr(sys, "_MEIPASS", os.path.dirname(os.path.abspath(__file__))), "save_editor_assets", "fonts")
PX = 2                                  # a game pixel is 2 x 2 in the frame (3 x 3 in the leaves)
INK, GOLD, PAPER = "#281810", "#ffe060", "#faf6e6"
_fonts = {}


def load_fonts():
    """{"title": family, "text": family}; the system's own fonts where a file is missing."""
    if not _fonts:
        def add(n):
            """Loads a font file; returns its family."""
            i = QFontDatabase.addApplicationFont(os.path.join(FONTS, n))
            f = QFontDatabase.applicationFontFamilies(i) if i >= 0 else []
            return f[0] if f else None
        _fonts["title"] = add("TombiPortTitle.ttf")
        _fonts["text"] = add("Nunito-Regular.ttf")
        add("Nunito-SemiBold.ttf")
        add("Nunito-Bold.ttf")
    return _fonts


def has_title_glyphs(text):
    """Luckiest Guy with Russian letters (title_font.py) has every letter of the launcher's languages but the Armenian."""
    return all(ord(c) < 0x370 or 0x410 <= ord(c) < 0x450 or c in "Ёё" or 0x2000 <= ord(c) < 0x2100 for c in text)


def title_font(px, text=""):
    """Font for the titles."""
    f = QFont()
    fam = load_fonts()["title"]
    if fam and has_title_glyphs(text):
        f.setFamily(fam)
    else:
        f.setWeight(QFont.Black)
        px = px * 0.86
    f.setPixelSize(max(6, round(px)))
    return f


def outlined(p, x, base, text, font, fill, edge=INK, width=5.0):
    """text from x on the baseline, with the game's dark outline"""
    path = QPainterPath()
    path.addText(QPointF(x, base), font, text)
    p.setRenderHint(QPainter.Antialiasing, True)
    pen = QPen(QColor(edge), width)
    pen.setJoinStyle(Qt.RoundJoin)
    p.strokePath(path, pen)
    p.fillPath(path, QColor(fill))


def cap_base(font, r):
    """the baseline that centres the capitals of font in r"""
    return r.center().y() + QFontMetricsF(font).capHeight() / 2


class Skin:
    """The pieces as pixmaps, enlarged with hard pixels."""
    def __init__(self, folder=None):
        self.folder = folder
        pics = None if folder else LS.fallback()
        im = {}
        for n in LS.PIECES:
            q = QImage(os.path.join(folder, n + ".png")) if folder else None
            if q is None or q.isNull():
                pics = pics or LS.fallback()
                c = pics[n]
                q = QImage(c.rgba(), c.w, c.h, c.w * 4, QImage.Format_RGBA8888).copy()
            im[n] = q.convertToFormat(QImage.Format_ARGB32_Premultiplied)
        big = lambda q, k: QPixmap.fromImage(q.scaled(q.width() * k, q.height() * k, Qt.IgnoreAspectRatio, Qt.FastTransformation))
        st = im["stone"].copy()
        p = QPainter(st)
        p.fillRect(st.rect(), QColor(44, 26, 20, 118))      # behind everything: darker than in the game
        p.end()
        self.stone = big(st, PX)
        self.bar = big(im["bar"], PX)
        self.win9 = big(im["win9"], PX)
        self.leaf = big(im["leaf"], 3)
        self.faces = [big(im["face%d" % i], 3) for i in range(3)]

    def window(self, p, r):
        """the cream window as a nine-slice in the rectangle r"""
        k, x, y, w, h = 8 * PX, r.x(), r.y(), r.width(), r.height()
        for dx, dw, sx in ((0, k, 0), (k, w - 2 * k, k), (w - k, k, 2 * k)):
            for dy, dh, sy in ((0, k, 0), (k, h - 2 * k, k), (h - k, k, 2 * k)):
                p.drawPixmap(QRect(x + dx, y + dy, dw, dh), self.win9, QRect(sx, sy, k, k))


class StoneRoot(QWidget):
    """The window: stone, and on it the page's pink field; the leaf button lies over the page and the bar."""
    def __init__(self, skin):
        super().__init__()
        self.skin, self.leaf, self.bar, self.field = skin, None, None, None

    def paintEvent(self, _e):
        """Paints the window's stone background."""
        p = QPainter(self)
        p.drawTiledPixmap(self.rect(), self.skin.stone)
        if self.field is not None:
            r = QRect(self.field.mapTo(self, QPoint(0, 0)), self.field.size())
            for k, c in ((4, INK), (2, "#aa826e")):
                p.fillRect(r.adjusted(-k, -k, k, k), QColor(c))
        p.end()

    def place(self):
        """Puts the leaf on the bar."""
        if self.leaf is not None and self.bar is not None:
            b = self.bar.geometry()
            self.leaf.move(self.width() - self.leaf.width() - 26, b.bottom() + 1 - self.leaf.height() - 1)
            self.leaf.raise_()
        self.update()

    def resizeEvent(self, e):
        """Places the leaf again when the size changes."""
        super().resizeEvent(e)
        self.place()


class PlankTab(QPushButton):
    """A page's tab: a plank with the name in outlined letters; the open page's hangs lower, in gold."""
    def __init__(self, skin, text, index):
        super().__init__(text)
        self.skin, self.px, self.index = skin, 20, index
        self.setCheckable(True)
        self.setCursor(Qt.PointingHandCursor)
        self.setFocusPolicy(Qt.NoFocus)
        self.setAttribute(Qt.WA_Hover)

    def need(self, px):
        """Width that a tab's text needs."""
        t = self.text().replace("&&", "&")
        return QFontMetricsF(title_font(px, t)).horizontalAdvance(t) + 22

    def paintEvent(self, _e):
        """Paints a tab."""
        p = QPainter(self)
        on, h = self.isChecked(), 24 * PX
        y = self.height() - h if on else 0
        w = self.width()
        p.drawTiledPixmap(QRect(0, y, w, h), self.skin.bar, QPoint(37 * 2 * self.index % 700, 0))
        if on:
            p.fillRect(QRect(0, y + 2, w, h - 8), QColor(255, 190, 80, 60))
        elif self.underMouse():
            p.fillRect(QRect(0, y + 2, w, h - 8), QColor(255, 220, 150, 46))
        else:
            p.fillRect(QRect(0, y + 2, w, h - 8), QColor(50, 20, 0, 60))
        for x in (0, w - PX):                                   # the plank's sawn ends
            p.fillRect(QRect(x, y, PX, h - 2 * PX), QColor(INK))
        t = self.text().replace("&&", "&")
        f = title_font(self.px, t)
        r = QRectF(0, y, w, h - 6)
        x = (w - QFontMetricsF(f).horizontalAdvance(t)) / 2
        outlined(p, x, cap_base(f, r), t, f, GOLD if on else PAPER, width=5 if self.px >= 17 else 4)
        p.end()


class TabRow(QWidget):
    """The tabs, sharing the width: the letters get smaller when the names are long, then the tabs take two rows."""
    DROP = 6

    def __init__(self, tabs):
        super().__init__()
        self.tabs, self.rows = tabs, 1
        for t in tabs:
            t.setParent(self)
        self.setSizePolicy(QSizePolicy.Expanding, QSizePolicy.Fixed)
        self.setFixedHeight(24 * PX + self.DROP)

    def shown(self):
        """Tabs that are not hidden."""
        return [t for t in self.tabs if not t.isHidden()]

    def lay(self):
        """Places the tabs in one or more rows."""
        ts, w, gap = self.shown(), self.width(), 4
        if not ts or w < 50:
            return
        for rows in (1, 2):
            n = (len(ts) + rows - 1) // rows
            parts = [ts[i:i + n] for i in range(0, len(ts), n)]
            for px in (20, 19, 18, 17, 16) if rows == 1 else (18, 17, 16, 15, 14, 13, 12):
                if all(sum(t.need(px) for t in q) + gap * (len(q) - 1) <= w for q in parts):
                    break
            else:
                continue
            break
        h = 24 * PX
        for r, q in enumerate(parts):
            need = [t.need(px) for t in q]
            spare = min((w - gap * (len(q) - 1) - sum(need)) / len(q), 44 if len(parts) == 1 else 200)
            x = 0.0
            for t, k in zip(q, need):
                t.px = px
                x1 = x + k + spare
                t.setGeometry(round(x), r * (h + 2), round(x1) - round(x), h + self.DROP)
                x = x1 + gap
        if len(parts) != self.rows:
            self.rows = len(parts)
            self.setFixedHeight(len(parts) * (h + 2) - 2 + self.DROP)
            self.updateGeometry()

    def resizeEvent(self, e):
        """Places the tabs again when the size changes."""
        super().resizeEvent(e)
        self.lay()


class Card(QFrame):
    """A cream window of the game."""
    def __init__(self, skin):
        super().__init__()
        self.skin = skin
        self.setObjectName("card")

    def paintEvent(self, _e):
        """Paints a window of the game's style."""
        p = QPainter(self)
        self.skin.window(p, self.rect())
        p.end()


class PlankBar(QFrame):
    """The bottom plank."""
    def __init__(self, skin):
        super().__init__()
        self.skin = skin
        self.setObjectName("bar")

    def paintEvent(self, _e):
        """Paints the wooden bar."""
        p = QPainter(self)
        r, t = self.rect(), self.skin.bar
        h, k = t.height(), t.height() // 2
        # taller than the plank: its top and bottom at the edges, the middle rows of the wood repeated between
        off = 0
        y = 0
        while y < r.height() - k:
            n = min(k if y == 0 else k - 8, r.height() - k - y)
            p.drawTiledPixmap(QRect(0, y, r.width(), n), t, QPoint(off, 0 if y == 0 else 10))
            y += n
            off += 170
        p.drawTiledPixmap(QRect(0, r.height() - k, r.width(), k), t, QPoint(0, h - k))
        p.end()


class Face(QWidget):
    """Tombi's face in the bar: laughing when the game is ready, angry when something is wrong."""
    MOOD = {"ok": 2, "bad": 1, "busy": 0, "info": 0}

    def __init__(self, skin):
        super().__init__()
        self.skin, self.level = skin, "info"
        self.setFixedSize(72, 72)

    def set_level(self, level):
        """Changes the face by the level of the message."""
        self.level = level
        self.update()

    def paintEvent(self, _e):
        """Paints the face."""
        p = QPainter(self)
        p.drawPixmap(0, 0, self.skin.faces[self.MOOD.get(self.level, 0)])
        p.end()


class LeafButton(QPushButton):
    """Play: the leaf button of the Select menu with the word in large letters."""
    def __init__(self, skin, text=""):
        super().__init__(text)
        self.skin, self.key_focus = skin, False
        self.setFixedSize(skin.leaf.size())
        self.setCursor(Qt.PointingHandCursor)
        self.setAttribute(Qt.WA_Hover)

    def focusInEvent(self, e):
        """Notes whether the focus came from the keyboard."""
        self.key_focus = e.reason() in (Qt.TabFocusReason, Qt.BacktabFocusReason)
        super().focusInEvent(e)

    def paintEvent(self, _e):
        """Paints a button."""
        p = QPainter(self)
        off = 3 if self.isDown() else 0
        p.drawPixmap(0, off, self.skin.leaf)
        if not self.isEnabled():
            dim = QPixmap(self.skin.leaf)
            q = QPainter(dim)
            q.setCompositionMode(QPainter.CompositionMode_SourceAtop)
            q.fillRect(dim.rect(), QColor(120, 104, 90, 150))
            q.end()
            p.drawPixmap(0, off, dim)
        words = self.text().replace("&&", "&")
        rows = [words]
        if QFontMetricsF(title_font(22, words)).horizontalAdvance(words) > self.width() - 14 and " " in words:
            a, b = words.rsplit(" ", 1)
            rows = [a, b]
        px = 38 if len(rows) == 1 else 24
        while px > 10 and any(QFontMetricsF(title_font(px, r)).horizontalAdvance(r) > self.width() - 14 for r in rows):
            px -= 1
        f = title_font(px, words)
        cap = QFontMetricsF(f).capHeight()
        step = cap + px * 0.42
        y = self.height() / 2 + 6 + off + cap / 2 - step * (len(rows) - 1) / 2
        hot = self.isEnabled() and (self.underMouse() or self.hasFocus() and self.key_focus)
        for r in rows:
            x = (self.width() - QFontMetricsF(f).horizontalAdvance(r)) / 2
            outlined(p, x, y, r, f, GOLD if hot else "#ffffff" if self.isEnabled() else "#d8d0c4", "#12300a", 7 if px > 26 else 5)
            y += step
        p.end()


class SwitchRow(QCheckBox):
    """A check box drawn as a switch whose text wraps: the switch at the right end of the row, or before the text (left)."""
    W, H, GAP = 40, 22, 9

    def __init__(self, text, art, left=False):
        super().__init__(text)
        self.art, self.left = art, left
        self.setCursor(Qt.PointingHandCursor)
        sp = QSizePolicy(QSizePolicy.Preferred if left else QSizePolicy.Expanding, QSizePolicy.Minimum)
        sp.setHeightForWidth(True)
        self.setSizePolicy(sp)

    def _text_h(self, w):
        """Height of the text for a width."""
        room = QRectF(0, 0, max(40, w - self.W - self.GAP), 4000)
        return QFontMetricsF(self.font()).boundingRect(room, Qt.TextWordWrap, self.text()).height()

    def hasHeightForWidth(self):
        """Qt: the height depends on the width."""
        return True

    def heightForWidth(self, w):
        """Qt: height for a width."""
        return max(26, int(self._text_h(w) + 5))

    def _natural(self):
        """Width with the text in one line."""
        return int(QFontMetricsF(self.font()).horizontalAdvance(self.text())) + self.W + self.GAP + 3

    def sizeHint(self):
        """Qt: preferred size."""
        w = self._natural() if self.left else 260
        return QSize(w, self.heightForWidth(w))

    def minimumSizeHint(self):
        """Qt: smallest size."""
        return QSize(min(180, self._natural()), 26)

    def hitButton(self, pos):
        """Qt: the whole control reacts to clicks."""
        return self.rect().contains(pos)

    def paintEvent(self, _e):
        """Paints the check box and its text."""
        p = QPainter(self)
        p.setPen(self.palette().color(self.foregroundRole()))
        p.setFont(self.font())
        k = self.W + self.GAP
        r = QRectF(k if self.left else 0, 0, self.width() - k, self.height())
        p.drawText(r, Qt.TextWordWrap | Qt.AlignVCenter | Qt.AlignLeft, self.text())
        n = "check_on" if self.isChecked() else "check_off"
        if not self.isEnabled():
            n += "_dis"
        elif self.underMouse() and not self.isChecked():
            n += "_hover"
        pm = QPixmap(os.path.join(self.art, n + ".png"))
        r = QRectF(0 if self.left else self.width() - self.W, (self.height() - self.H) // 2, self.W, self.H)
        p.setRenderHint(QPainter.SmoothPixmapTransform)
        p.drawPixmap(r, pm, QRectF(pm.rect()))
        if self.hasFocus():
            p.setPen(QPen(QColor("#3f7d16"), 2))
            p.drawRect(r.adjusted(1, 1, -1, -1))
        p.end()


class Flow(QLayout):
    """Buttons side by side, the ones that do not fit on the next line."""
    def __init__(self, *widgets, gap=8):
        super().__init__()
        self.items, self.gap = [], gap
        self.setContentsMargins(0, 0, 0, 0)
        for w in widgets:
            self.addWidget(w)

    def addItem(self, i):
        """Qt layout: adds a control."""
        self.items.append(i)

    def count(self):
        """Qt layout: number of controls."""
        return len(self.items)

    def itemAt(self, i):
        """Qt layout: control i."""
        return self.items[i] if 0 <= i < len(self.items) else None

    def takeAt(self, i):
        """Qt layout: removes control i."""
        return self.items.pop(i) if 0 <= i < len(self.items) else None

    def expandingDirections(self):
        """Qt layout: does not take more room than it needs."""
        return Qt.Orientation(0)

    def hasHeightForWidth(self):
        """Qt: the height depends on the width."""
        return True

    def heightForWidth(self, w):
        """Qt: height for a width."""
        return self._lay(QRect(0, 0, w, 0), False)

    def setGeometry(self, r):
        """Qt: places the controls in a rectangle."""
        super().setGeometry(r)
        self._lay(r, True)

    def sizeHint(self):
        """Qt: preferred size."""
        s = [i.sizeHint() for i in self.items if not i.isEmpty()]
        return QSize(sum(q.width() for q in s) + self.gap * max(0, len(s) - 1), max([q.height() for q in s] or [0]))

    def minimumSize(self):
        """Qt: smallest size."""
        s = [i.minimumSize() for i in self.items if not i.isEmpty()]
        return QSize(max([q.width() for q in s] or [0]), max([q.height() for q in s] or [0]))

    def _lay(self, r, place):
        """Places the controls in lines, or only measures them."""
        x, y, line = r.x(), r.y(), 0
        for i in self.items:
            if i.isEmpty():
                continue
            q = i.sizeHint()
            if line and x + q.width() > r.right() + 1:
                x, y, line = r.x(), y + line + self.gap, 0
            if place:
                i.setGeometry(QRect(QPoint(x, y), q))
            x += q.width() + self.gap
            line = max(line, q.height())
        return y + line - r.y()


def flow(*widgets, margins=(0, 0, 0, 0)):
    """Control that places others in lines."""
    w = QWidget()
    lay = Flow(*widgets)
    lay.setContentsMargins(0, 0, 0, 0)
    if any(margins):                       # (a box around it carries the margins)
        w.setContentsMargins(*margins)
    w.setLayout(lay)
    sp = QSizePolicy(QSizePolicy.Expanding, QSizePolicy.Minimum)
    sp.setHeightForWidth(True)
    w.setSizePolicy(sp)
    return w


_skins = {}


def skin(folder):
    """The Skin of a folder (None: the drawn one), made once."""
    if folder not in _skins:
        _skins[folder] = Skin(folder)
    return _skins[folder]
