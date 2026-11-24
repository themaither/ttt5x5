#include <config.h>

#include <imath.h>
#include <5x5.h>
#include <camera.h>
#include <completed.h>
#include <btn.h>
#include <raylib.h>
#include <stddef.h>
#include <stdio.h>
#include <math.h>
#include <assert.h>
#include <draw_field.h>
#include <draw.h>
#include <assets.h>

/* lerp with small alignment logic to work with animations */
static float
lerp (float lhs, float rhs, float c)
{
  if (fabs (lhs - rhs) < 0.01)
  {
    if (c > 0.5)
      return rhs;
    else
      return lhs;
  }

  return lhs * c + rhs * (1 - c);
}

static int player_x = 0;
static int player_y = 0;

static float player_x_interp = 0.f;
static float player_y_interp = 0.f;

static int press_x = 0;
static int press_y = 0;

static float press_animation = 0.f;
static float win_animation = 0.f;

static Texture2D session_texture;
static Texture2D leave_texture;
static Texture2D moves_texture;
static Texture2D key_esc_texture;
static Texture2D key_r_texture;
static Texture2D hint_controls_texture;
static Texture2D hint_objective_texture;
static Texture2D restart_texture;

static int mouse = 0;

/* what cursor is on */
static int whaton = 0;
static int whaton2 = 0;

static int leaving = 0;

static int moves = 0;

void
session_reset (void)
{
  leaving = 0;
  whaton = 0;
  moves = 0;
}

static Texture2D
LoadTextureFromMemory (unsigned char *data, int length)
{
  Image image = LoadImageFromMemory(".png", data, length);
  Texture2D texture = LoadTextureFromImage (image);
  UnloadImage (image);
  return texture;
}

void
session_init (void)
{
}

void
autodep_session_init (void)
{
  static int imported = 0;

  if (imported)
    return;

  autodep_completed_init ();

  session_init ();
  imported = 1;
}

void
session_ginit (void)
{
  leave_texture = LoadTextureFromMemory (assets_leave, assets_leave_len);
  restart_texture = LoadTextureFromMemory (assets_restart, assets_restart_len);
  session_texture = LoadTextureFromMemory (assets_session, assets_session_len);
  moves_texture = LoadTextureFromMemory (assets_moves, assets_moves_len);
  key_r_texture = LoadTextureFromMemory (assets_key_r, assets_key_r_len);
  key_esc_texture = LoadTextureFromMemory (assets_key_esc, assets_key_esc_len);
  hint_controls_texture = LoadTextureFromMemory (assets_hint_controls,
                                                 assets_hint_controls_len);
  hint_objective_texture = LoadTextureFromMemory (assets_hint_objective,
                                                 assets_hint_objective_len);
}

void
autodep_session_ginit (void)
{
  static int imported = 0;

  if (imported)
    return;

  autodep_Draw_init ();
  autodep_DrawField_init ();

  session_ginit ();
  imported = 1;
}

int
session_leaving (void)
{
  return leaving;
}

void
session_update (void)
{
  {
    Vector2 delta = GetMouseDelta ();
    int x = GetMouseX ();
    int y = GetMouseY ();

    /*
    if (GetTouchPointCount () > 0)
      {
        puts ("Touc");
        x = GetTouchX ();
        y = GetTouchY ();
      }
      */

    if (fabs (delta.x) > 0. && fabs (delta.y) > 0.)
      mouse = 1;

    if (mouse)
      {
        if (x >= 2 && x <= 81)
          if (y >= 2 && y<= 34)
            {
              whaton = 1;
              whaton2 = 0;
            }

        if (x >= 120 && x <= 120 + 68)
          if (y >= 2 && y<= 34)
            {
              whaton = 1;
              whaton2 = 1;
            }

        if (x >= 200 && x <= 200 + 240)
          if (y >= 51 && y <= 51 + 240)
            {
              whaton = 0;
              player_x = (x - 200) * 5 / 240;
              player_y = (y - 51) * 5 / 240;
            }
      }
  }

  _5x5_select (0);

  if (whaton == 1)
    {
      if (IsKeyPressed (KEY_S))
        {
          BtnAbort ();
          whaton = 0;
          mouse = 0;
        }

      if (whaton2 == 0 && IsBtnPressed ())
        {
          leaving = 1;
          _5x5_resetgame ();
#ifdef BUILDLEVEL
          printf ("break;\n");
#endif
        }

      if (whaton2 == 1 && IsBtnPressed ())
        {
          _5x5_startpattern ();
          if (!mouse)
            whaton = 0;
        }
    }

  /* controls for pattern cursor */
  else if (whaton == 0)
    {
      if (IsKeyPressed (KEY_D))
        {
          ++player_x;
          mouse = 0;
        }

      if (IsKeyPressed (KEY_A))
        {
          --player_x;
          mouse = 0;
        }

      if (IsKeyPressed (KEY_W))
        {
          --player_y;
          mouse = 0;
        }

      if (IsKeyPressed (KEY_S))
        {
          ++player_y;
          mouse = 0;
        }

      if (IsBtnPressedRN ())
        {
          _5x5_interact (player_x, player_y);
#ifdef BUILDLEVEL
          printf ("_5x5_interact (%d, %d);\n", player_x, player_y);
#endif
          ++moves;

          press_x = player_x;
          press_y = player_y;
          press_animation = 1.;
          if (_5x5_matches ())
            win_animation = 1.;

          if (_5x5_won ())
            complete ();
        }
    }

  if (IsKeyPressed (KEY_ESCAPE))
    {
      BtnAbort ();
      whaton = 1;
      whaton2 = 0;
    }

  if (IsKeyPressed (KEY_R))
    {
      BtnAbort ();
      whaton = 1;
      whaton2 = 1;
    }

  press_animation = fmax (0.f, press_animation - GetFrameTime () * 2.f);
  win_animation   = fmax (0.f, win_animation   - GetFrameTime () * 2.f);

  player_x = clamp (player_x, 0, 4);
  player_y = clamp (player_y, 0, 4);

  player_x_interp = lerp (player_x, player_x_interp, 0.9);
  player_y_interp = lerp (player_y, player_y_interp, 0.9);

  BeginDrawing ();

  DrawTexture (session_texture, 0, 0, WHITE);

  _5x5_select (0);
  if (win_animation > .8)
    DrawField240_green_selected (200, 51);
  else if (win_animation > .4 && win_animation < .6)
    DrawField240_green_selected (200, 51);
  else
    DrawField240_selected (200, 51);

  _5x5_select (1);
  DrawField80_selected (280, 306);

  setcamx (200);
  setcamy (51);
  DrawRectangle
    (x (press_x * 48) - 48 * (1.f - (press_animation * press_animation)),
     y (press_y * 48) - 48 * (1.f - (press_animation * press_animation)),
     48 + 48 * 2 * (1.f - (press_animation * press_animation)),
     48 + 48 * 2 * (1.f - (press_animation * press_animation)),
     ColorAlpha (WHITE, press_animation));

  if (whaton == 0)
    DrawCursor (x (player_x_interp * 48), y (player_y_interp * 48), 48);

  if (whaton == 1 && whaton2 == 0 && IsBtnDown ())
    DrawButton (leave_texture, 2, 2, 80, 32, 2);
  else if (whaton == 1 && whaton2 == 0)
    DrawButton (leave_texture, 2, 2, 80, 32, 1);
  else
    DrawButton (leave_texture, 2, 2, 80, 32, 3);

  DrawTexture (key_esc_texture, 75, 11, WHITE);

  if (whaton == 1 && whaton2 == 1 && IsBtnDown ())
    DrawButton (restart_texture, 120, 2, 68, 32, 2);
  else if (whaton == 1 && whaton2 == 1)
    DrawButton (restart_texture, 120, 2, 68, 32, 1);
  else
    DrawButton (restart_texture, 120, 2, 68, 32, 3);

  DrawTexture (key_r_texture, 185, 11, WHITE);

  DrawTexture (moves_texture, 336, 2, WHITE);
  DrawNumber3 (moves, 400, 6);

  if (completed_getid () == 0)
    {
      DrawTexture (hint_controls_texture, 450, 60, WHITE);
      DrawTexture (hint_objective_texture, 40, 195, WHITE);
    }

  EndDrawing ();
}
