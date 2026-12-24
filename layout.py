#!/usr/bin/env python3
"""Dark Market: a status line, a title and one list, filled by app.c."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [os.path.join(os.environ.get('FB') or os.path.join(HERE, '../FruitBasket'), 'sdk/layout')]
from phonekit import App, look, ui
from phonekit.ui import LP, bind_text, label, list_view, stack
app = App(name='Dark Market', slug='ransom', glyph='APP_ICON_MAP_SMALL', icon='icon.png', game='01.002.001', version='0.6.0',
          author=os.environ.get('APP_AUTHOR', ''), description='Someone in your trunk? Call their family, or put them up for auction', **look.app_args())
GREEN = 'COLOR_VALUE_POSITIVE'         # everything in the green of an old terminal
look.INK = GREEN
look.use(app, {0: 'd4rk_m4rket', 1: 'd4rk_m4rket'})
status, title = app.text('status'), app.text('title')
def state(rows, s, t): return {'rows': len(rows), 'texts': {status: s, title: t, **{k: v for i, (a, b) in enumerate(rows) for k, v in ((ui.RowPaths(i).title, a), (ui.RowPaths(i).subtitle, b))}}}
PREVIEW_STATES = {
    'home': state([('Nobody in your trunk', ' '), ('Hold someone up', 'Aim a gun at them'), ("Tie up who's next to me", ' '), ('The bag with your money', '40 m NE'), ('Or straight to my wallet', '$2,500'), ('My hideout', '640 m NE'), ('My wallet', '$6,250'), ('How it works', ' '), ('What the game says', ' ')], '> Phone away, aim a gun at them. The rest follows', 'root@d4rk:~$ 3 paid, $8,100 so far'),
    'victim': state([('Where', 'Tied up, bag on'), ('Force them into my car', ' '), ('Set the scene', 'Begging'), ('Call the family', 'A brother'), ('Sell at auction', ' '), ('Call it off', ' ')], '> Rosa Delgado is tied up, bag on', 'root@d4rk:~$ open rosa_delgado'),
    'scene': state([('Do it all', 'Pose, blood, storm'), ('Pose', 'Begging'), ('Take the bag off', ' '), ('Bag higher', ' '), ('Bag lower', ' '), ('Turn the bag', ' '), ('Blood on the floor', 'More'), ('Midnight and thunder', 'On')], "> Midnight. Nobody can hear them", 'root@d4rk:~$ scene rosa_delgado')}
def row(r):
    return [label('TXT_Name', ' ', 'WIDGET_SUBHEADER_TEXT', LP(ha='HALIGN_LEFT', va='VALIGN_CENTER', m=(28, 0, 350, 0)), color=look.INK, size=38, binding=bind_text(r.title), ellipsis=True),
            label('TXT_Val', ' ', 'WIDGET_SUBHEADER_TEXT', LP(ha='HALIGN_RIGHT', va='VALIGN_CENTER', m=(0, 0, 28, 0)), color='COLOR_PURE_WHITE', size=34, halign='RIGHT', binding=bind_text(r.subtitle))]
def menu():
    line = lambda name, text, color, size, m: label(name, ' ', 'WIDGET_SUBHEADER_TEXT', LP(ha='HALIGN_CENTER', m=m), color=color, size=size, binding=bind_text(text))
    return stack('STACK_Menu', [line('TXT_Status', status, 'COLOR_PURE_WHITE', look.pt(14), (0, 16, 0, 6)), line('TXT_ListTitle', title, look.GRAY, look.pt(13), (0, 0, 0, 14)),
                                list_view('LIST_Main', rows=32, row_h=92, row=row, gap=3, radius=2, bg='COLOR_BACKGROUND_XDARK')], LP(), padding=0)
@app.screen
def home(): return menu()
@app.page(1)        # the same again: Circle on it goes to page 0 (app.c)
def sub(): return menu()
if __name__ == '__main__': app.main()
