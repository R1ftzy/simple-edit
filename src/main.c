#define VERSION "v0.4.1"

#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <string.h>
#include <stdbool.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <io.h>
#define BUFFER_SIZE 32768
#define BACKSPACE 8
#define ESCAPE 27
#define ARROW_LEFT 75
#define ARROW_RIGHT 77
#ifdef DEV
  #define BUILD_MODE "-DEV"
#else
  #define BUILD_MODE ""
#endif

typedef enum
{
  NONE,
  QUIT,
  SAVE_AND_QUIT,
} ExitType;

typedef enum
{
  NORMAL,
  INSERT
} Mode;

typedef struct 
{
  char buffer[BUFFER_SIZE];
  int len;
  int cursor;
  bool modified;
  Mode mode;
  bool exit;
  ExitType exit_type;
  const char *filename;
} Editor;

static Editor E;

bool enable_ansi(void);
bool ansi_support = false;
void startDrawing(void);
int bufferLoad(FILE *file);
void drawBuffer(void);
void drawHeader(void);
void shiftRight(void);
void shiftLeft(void);
int saveFile(void);
void handleInput(int key);
void initEditor(void);
void loadFile(void);

int main(int argc, char *argv[])
{
  ansi_support=enable_ansi();
  if(ansi_support==true){
    printf("\033[?1049h");
    fflush(stdout);
  }
  initEditor();
  E.filename = (argc >= 2) ? argv[1] : "untitled.txt";
  loadFile();
  int key;
  while (!E.exit)
  {
    startDrawing();
    drawHeader();
    drawBuffer();
    key = _getch();
    handleInput(key);
  }
  if(ansi_support==true){
    printf("\033[?1049l");
    fflush(stdout);
  }
  printf("##SIMPLE-EDIT VERSION: %s%s\n\n", VERSION, BUILD_MODE);
  if (E.exit_type == SAVE_AND_QUIT)
  {
    saveFile();
    printf("## \"%s\" - saved successfully :D\n", E.filename);
  }
  else if (E.exit_type == QUIT)
    printf("## \"%s\" - unsaved changes discarded >:C\n", E.filename);
  else if (E.exit_type == NONE)
    printf("## \"%s\" - closed :P\n", E.filename);    

  return 0;
}

bool enable_ansi(void)
{
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE)
        return false;

    DWORD mode = 0;
    if (!GetConsoleMode(hOut, &mode))
        return false;

    if (!SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
        return false;

    return true;
}
void initEditor(void)
{
  E.filename = "untitled.txt";
  E.mode = NORMAL;
  E.modified = false;
  E.exit = false;
  E.exit_type = NONE;
  E.buffer[0]='\0';
  E.len = 0;
  E.cursor = 0;
}

void loadFile(void)
{
  FILE *file = fopen(E.filename, "r");
  if (file)
  {
    E.len = bufferLoad(file);
    fclose(file);
  }
  else 
  {
    E.buffer[0]='\0';
    E.len = 0;
  }
  E.cursor = E.len;
}

void handleInput(int key)
{
  if (key == 0 || key == 224)
  {
    int extended = _getch();
    switch (extended)
    {
    case ARROW_LEFT:
      if (E.cursor > 0)
        E.cursor--;
      break;
    case ARROW_RIGHT:
      if (E.cursor < E.len)
        E.cursor++;
      break;
    }
    return;
  }
  if (E.mode == NORMAL)
  {
    if (key == 'i')
      E.mode = INSERT;
    else if (key == 'w'){
      E.exit_type = SAVE_AND_QUIT;
      E.exit=true;
      return;
    }
    else if (key == 'q')
    {
      if (E.modified == true)
      {
        printf("\n\nUnsaved changes detected D:\n|--[q] Discard changes, [w] Save and exit, [s] Save and continue, [esc] Cancel: ");
        key = _getch();
        if (key == 'q'){
          E.exit_type = QUIT;
          E.exit=true;
          return;
        }
        if (key == 'w'){
          E.exit_type = SAVE_AND_QUIT;
          E.exit=true;
          return;
        }
      }
      else{
        E.exit=true;
        return;
      }
    }
    if (key == 's')
    {
      saveFile();
      E.modified = false;
    }
    return;
  }
  else if (E.mode == INSERT)
  {
    if (key == ESCAPE)
    {
      E.mode = NORMAL;
      return;
    }
    if (key == '\r')
    {
      E.modified = true;
      if (E.len < BUFFER_SIZE - 1)
      {
        shiftRight();
        E.buffer[E.cursor++] = '\n';
        E.len++;
      }
      return;
    }
    if (key == BACKSPACE && E.cursor > 0)
    {
      E.modified = true;
      E.len--;
      E.cursor--;
      shiftLeft();
      return;
    }

    if (E.len < BUFFER_SIZE - 1 && key >= 32 && key <= 126)
    {
      E.modified = true;
      shiftRight();
      E.buffer[E.cursor++] = (char)key;
      E.len++;
    }
  }
}

void startDrawing(void)
{
  if(ansi_support)
    _write(1, "\033[H", 3);
  else
    system("cls");
}

void drawHeader(void){
  char header[512];
  int n = snprintf(header, sizeof(header), "##SIMPLE-EDIT VERSION: %s%s\n\n##CURRENT FILE: \"%s\" %s\nINDEX<%d/%d>, MODE = %-20s\n|--[i] INSERT mode, [esc] NORMAL mode, [s] save, [w] save and quit, [q] quit without saving\n~\n~\n", VERSION, BUILD_MODE, E.filename, (E.modified==true)?"(modified)":"          ", E.cursor, E.len, (E.mode==NORMAL)?"NORMAL":"INSERT");
  if (n < 0)
    return;
  _write(1, header, (unsigned int)n);
}

void drawBuffer(void)
{
  if(ansi_support)
  _write(1, "\033[0J", 4);
  _write(1, E.buffer, (unsigned int)E.cursor);
  _write(1, "|", 1);
  _write(1, E.buffer+E.cursor, (unsigned int)E.len-(unsigned int)E.cursor);
}

void shiftRight(void)
{
  memmove(E.buffer + E.cursor + 1, E.buffer + E.cursor, (size_t)E.len - (size_t)E.cursor+1);
}

void shiftLeft(void)
{
  memmove(E.buffer + E.cursor, E.buffer + E.cursor + 1, (size_t)E.len - (size_t)E.cursor);
}

int bufferLoad(FILE *file)
{
  int c;
  int i = 0;
  while ((c = fgetc(file)) != EOF && i < BUFFER_SIZE - 1)
    E.buffer[i++] = (char)c;
  E.buffer[i] = '\0';
  return i;
}

int saveFile(void)
{
  FILE *file = fopen(E.filename, "w");
  if (!file)
    return 1;
  fwrite(E.buffer, 1, (size_t)E.len, file);
  fclose(file);
  return 0;
}
