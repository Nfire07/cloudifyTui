#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "include/arrays.h"
#include "include/files.h"
#include "include/strings.h"
#include "include/tui.h"

void drawScene(double minX, double maxX, double minY, double maxY, TuiInput* input, Array fileList, String currentPath, int scrollOffset) {
    tuiClearScreen();
    
    tuiSetSearchTerm(input->buffer);
    
    tuiGoToXY(1, 1);
    tuiStyle(TUI_STYLE_BOLD);
    tuiColor(TUI_GREEN);
    printf("DIR: %s", currentPath->data);
    tuiStyle(TUI_STYLE_RESET);
    tuiColor(TUI_DEFAULT);

    int listStartY = 8;
    int termHeight = tuiGetTerminalHeight();
    int availableLines = termHeight - listStartY - 2;

    if (availableLines < 1) availableLines = 1;

    int endIndex = scrollOffset + availableLines;
    if (endIndex > (int)fileList->len) endIndex = (int)fileList->len;

    for (int i = scrollOffset; i < endIndex; i++) {
        tuiGoToXY(2, listStartY + (i - scrollOffset));
        void* elementPtr = arrayGetRef(fileList, i); 
        tuiPrinterStringHighlight(elementPtr, false);
    }
    
    tuiDrawInput(input);
    
    tuiGoToXY(0, termHeight);
    tuiStyle(TUI_STYLE_BOLD);
    printf("Viewport: [%d/%d] | [ESC] Exit | [TAB] Auto-Complete | [INVIO] CD", scrollOffset + 1, (int)fileList->len);
    tuiStyle(TUI_STYLE_RESET);

    tuiUpdate(); 
}

int main() {
    tuiInit();

    double minX = -10.0;
    double maxX = 10.0;
    double minY = -5.0;
    double maxY = 5.0;

    String currentPath = stringNew("/");
    Array files = fileGetList(currentPath->data, true); 

    TuiInput input = tuiInputCreate(1, 5, 3, tuiGetTerminalWidth() - 10, "Go to...", 255);
    input.isFocused = true;

    strncpy(input.buffer, "", input.bufferSize - 1); 
    input.currentLen = 0;
    
    bool needsRedraw = true;
    char tempPathBuffer[2048];
    int scrollOffset = 0;

    while(1) {
        if (needsRedraw) {
            drawScene(minX, maxX, minY, maxY, &input, files, currentPath, scrollOffset);
            needsRedraw = false;
        }

        int key = tuiReadKey();
        
        if (key != TUI_KEY_NONE) {
            
            if (key == TUI_KEY_ESC) {
                break;
            } 
            else if (key == TUI_KEY_UP) {
                if (scrollOffset > 0) {
                    scrollOffset--;
                    needsRedraw = true;
                }
            }
            else if (key == TUI_KEY_DOWN) {
                int termHeight = tuiGetTerminalHeight();
                int listStartY = 8;
                int availableLines = termHeight - listStartY - 2;
                
                if (scrollOffset < (int)files->len - availableLines) {
                    scrollOffset++;
                    needsRedraw = true;
                }
            }
            else if (key == TUI_KEY_TAB) {
                if (input.currentLen > 0) {
                    for(int i = 0; i < (int)files->len; i++) {
                        String* strObj = (String*)arrayGetRef(files, i);
                        if (strncmp((*strObj)->data, input.buffer, input.currentLen) == 0) {
                            strncpy(input.buffer, (*strObj)->data, input.bufferSize - 1);
                            input.currentLen = strlen(input.buffer);
                            break;
                        }
                    }
                }
                needsRedraw = true;
            }
            else if (key == TUI_KEY_ENTER) {
                if (strlen(input.buffer) > 0) {
                    
                    if (input.buffer[0] == '/') {
                        snprintf(tempPathBuffer, sizeof(tempPathBuffer), "%s", input.buffer);
                    } 
                    else if (strcmp(input.buffer, ".") == 0) {
                        snprintf(tempPathBuffer, sizeof(tempPathBuffer), "%s", currentPath->data);
                    }
                    else {
                        if (strcmp(currentPath->data, "/") == 0) {
                            snprintf(tempPathBuffer, sizeof(tempPathBuffer), "/%s", input.buffer);
                        } else {
                            snprintf(tempPathBuffer, sizeof(tempPathBuffer), "%s/%s", currentPath->data, input.buffer);
                        }
                    }

                    Array newFiles = fileGetList(tempPathBuffer, true);
                    
                    if (newFiles != NULL && newFiles->len > 0) {
                        arrayFree(files, stringFreeRef);
                        files = newFiles;
                        
                        stringFree(currentPath);
                        currentPath = stringNew(tempPathBuffer);
                        
                        input.buffer[0] = '\0';
                        input.currentLen = 0;
                        scrollOffset = 0;
                    }
                }
                needsRedraw = true;
            }
            else {
                tuiUpdateInput(&input, key);
                scrollOffset = 0;
                needsRedraw = true;
            }
        }

        if (tuiHasResized()) {
            input.width = tuiGetTerminalWidth() - 10;
            needsRedraw = true;
        }
        
        tuiSleep(20); 
    }

    tuiClose();
    tuiInputFree(&input);
    stringFree(currentPath);
    arrayFree(files, stringFreeRef);
    return 0;
}