#!/usr/bin/env python3
"""Dark Market: a status line, a title and one list, filled by app.c."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [os.path.join(os.environ.get('FB') or os.path.join(HERE, '../FruitBasket'), 'sdk/layout')]
from phonekit import App, look, ui
from phonekit.ui import LP, bind_text, image, label, list_view, stack
app = App(name='Dark Market', slug='ransom', glyph='APP_ICON_MAP_SMALL', icon='icon.png', game='01.002.001', version='0.9.0',
          author=os.environ.get('APP_AUTHOR', ''), description='Someone in your trunk? Call their family, or put them up for auction', **look.app_args())
GREEN = 'COLOR_VALUE_POSITIVE'         # everything in the green of an old terminal
look.INK = GREEN
look.use(app, {0: 'd4rk_m4rket', 1: 'd4rk_m4rket'})
status, title = app.text('status'), app.text('title')
def state(rows, s, t, tall=(), small=(), pic=()): return {'rows': len(rows), 'ints': {ui.RowPaths(i).icon: 2 if i in tall else 3 if i in small else 4 if i in pic else 1 for i in range(len(rows))}, 'texts': {status: s, title: t, **{k: v for i, (a, b) in enumerate(rows) for k, v in ((ui.RowPaths(i).title, a), (ui.RowPaths(i).subtitle, b))}}}
PREVIEW_STATES = {
    'wallet': state([('Brenda Castillo', '1985'), ("The picture was taken on a bad day. Brenda never got around to a new one.", ' '), ('The next thing', '1 of 5')], "> Somebody's whole life, in a pocket", 'root@d4rk:~$ open wallet/brenda_castillo', tall=(1,), pic=(0,)),
    'life': state([('They look at you', 'On'), ('They make a sound', 'Trying...'), ('They sweat', 'Try it'), ("Stand next to them. Nothing goes on until you've seen it yourself.", ' ')], '> Listen. It takes a moment...', 'root@d4rk:~$ make them_real', tall=(3,)),
    'family': state([('Denise, mother', 'By the phone'), ('Walter, uncle', 'Back at work'), ('Danny, brother', 'Not talking'), ("Denise does the books for a church. Walter keeps a vegetable garden. The rent is two weeks behind.", ' '), ("Denise thinks Walter always took Rosa's side. Rosa has a boy of 6.", ' '),
        ("Day 1.  Rosa didn't come home", ' '), ('Day 1.  You called Denise', ' '), ('Day 1.  You asked for $5,000', ' '), ('Day 1.  Denise offered $450', ' '), ('Day 2.  You sent a photo of what you did', ' ')], '> These people have names too', 'root@d4rk:~$ cat family/rosa_delgado', tall=(3, 4), small=(5, 6, 7, 8, 9)),
    'story': state([('Brenda Castillo', '41, woman'), ('PyramidQueen', '$6,350'), ('Brenda carries drugs over the border now. They showed her a photo of her front door, and that was enough.', ' '), ("Fourth trip. Brenda knows the guards' shifts by heart. She still throws up before every one.", ' '), ("Brenda has two children. The youngest sets the table for four every night, and won't let anyone take the plate away.", ' '), ('Tip off the police', ' ')], '> This is what you sold', 'root@d4rk:~$ cat brenda_castillo', tall=(2, 3, 4)),
    'sold': state([('Brenda Castillo', 'Forced courier *'), ('Ray Boone', 'Back home'), ('Dana Hobbs', 'Found alive'), ('Luis Ferro', 'Illegal mine'), ('Omar Vance', 'Sold')], '> You did this', 'root@d4rk:~$ cat sold.log'),
    'home': state([('Nobody in your trunk', ' '), ('Hold someone up', 'Aim a gun at them'), ("Tie up who's next to me", ' '), ('The bag with your money', '40 m NE'), ('Or straight to my wallet', '$2,500'), ('My hideout', '640 m NE'), ('My wallet', '$6,250'), ('How it works', ' '), ('What the game says', ' ')], '> Phone away, aim a gun at them. The rest follows', 'root@d4rk:~$ ls'),
    'victim': state([('Where', 'Tied up, bag on'), ('Force them into my car', ' '), ('Set the scene', 'Begging'), ('Call the family', 'Denise, mother'), ('Sell at auction', ' '), ('Who is missing them', '3 people'), ('Their wallet', ' '), ('"My boy can\'t sleep if I don\'t say goodnight."', ' '), ('Make them real', '2 on'), ('Call it off', ' ')], '> Rosa Delgado is tied up, bag on', 'root@d4rk:~$ open rosa_delgado', tall=(7,)),
    'scene': state([('Do it all', 'Pose, blood, storm'), ('Pose', 'Begging'), ('Take the bag off', ' '), ('Bag higher', ' '), ('Bag lower', ' '), ('Turn the bag', ' '), ('Blood on the floor', 'More'), ('Midnight and thunder', 'On')], "> Midnight. Nobody can hear them", 'root@d4rk:~$ scene rosa_delgado')}
def row(r):
    return [label('TXT_Name', ' ', 'WIDGET_SUBHEADER_TEXT', LP(ha='HALIGN_LEFT', va='VALIGN_CENTER', m=(28, 0, 350, 0)), color=look.INK, size=38, binding=bind_text(r.title), ellipsis=True),
            label('TXT_Val', ' ', 'WIDGET_SUBHEADER_TEXT', LP(ha='HALIGN_RIGHT', va='VALIGN_CENTER', m=(0, 0, 28, 0)), color='COLOR_PURE_WHITE', size=34, halign='RIGHT', binding=bind_text(r.subtitle))]
def tale(r):     # a few lines of text
    return [label('TXT_Tale', ' ', 'WIDGET_SUBHEADER_TEXT', LP(w=744, ha='HALIGN_LEFT', va='VALIGN_CENTER', m=(28, 0, 28, 0)), color='COLOR_PURE_WHITE', size=33, halign='LEFT', binding=bind_text(r.title), wrap=True)]
def line_(r):    # one line, small: what they remember
    return [label('TXT_Line', ' ', 'WIDGET_SUBHEADER_TEXT', LP(ha='HALIGN_LEFT', va='VALIGN_CENTER', m=(28, 0, 28, 0)), color=look.GRAY, size=32, binding=bind_text(r.title), ellipsis=True)]
def thing(r):    # something from a wallet. On the licence: their name, and the year they were born
    import PIL.Image
    p = app.picture(PIL.Image.open(os.path.join(HERE, 'papers/licence.png')).convert('RGBA'), 256, slot='PAPER')
    return [image('IMG_Thing', p, LP(640, 640, ha='HALIGN_CENTER', va='VALIGN_CENTER'), color='COLOR_PURE_WHITE')] + [
        label(n, ' ', 'WIDGET_SUBHEADER_TEXT', LP(ha='HALIGN_LEFT', va='VALIGN_TOP', m=(330, y, 0, 0)), color='COLOR_PURE_BLACK', size=36, halign='LEFT', binding=bind_text(t)) for n, t, y in (('TXT_Whose', r.title, 250), ('TXT_Born', r.subtitle, 338))]
def menu():
    line = lambda name, text, color, size, m: label(name, ' ', 'WIDGET_SUBHEADER_TEXT', LP(ha='HALIGN_CENTER', m=m), color=color, size=size, binding=bind_text(text))
    return stack('STACK_Menu', [line('TXT_Status', status, 'COLOR_PURE_WHITE', look.pt(14), (0, 16, 0, 6)), line('TXT_ListTitle', title, look.GRAY, look.pt(13), (0, 0, 0, 14)),
                                list_view('LIST_Main', rows=32, looks=[(92, 0, 0, row), (190, 1, 1, tale), (66, 2, 2, line_), (664, 3, 3, thing)], gap=3, radius=2, bg='COLOR_BACKGROUND_XDARK')], LP(), padding=0)
@app.screen
def home(): return menu()
@app.page(1)        # the same again: Circle on it goes to page 0 (app.c)
def sub(): return menu()
if __name__ == '__main__': app.main()
