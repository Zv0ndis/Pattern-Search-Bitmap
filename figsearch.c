#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define INVALID -1
#define VALID 0

#define ARGUMENT_OPTION_INDEX 1
#define FILENAME_INDEX 2

#define HLINE 11
#define VLINE 22
#define SQUARE 3
#define HELP 4
#define TEST 5

typedef struct {
  int x;
  int y;
  int endX;
  int endY;
  int length;
} Shape;

typedef struct {
  bool **matrix;
  int rows;
  int columns;
  char *filename;
} Bitmap;

//porovnani dvou stringu
bool stringCompare(char *string1, char *string) {
  if (strlen(string1) != strlen(string)) {
    return false;
  }
  for (unsigned long i = 0; i < strlen(string); i++) {
    if (string1[i] != string[i]) {
      return false;
    }
  }
  return true;
}

//vytiskne souradnice leveho horniho a praveho dolniho pixelu => R1 C1 R2 C2
void printCoordinatesOfShape(Shape *result){
  if (result->length < 0) {
    printf("Not Found\n");
  } else {
    printf("%d %d %d %d\n", result->x, result->y, result->endX, result->endY);
  }
}

//metoda na nalezeni nejvetsi horizontalni cary
//prochazi matici a na 1 pocita dalsi jednicky pred ni
void findHline(Bitmap *bitmap,Shape *result) {
  Shape temp = {0, 0, 0, 0, 0}; // pomocny Shape pro ukladani vysledku

//prochazeni matice
  for (int i = 0; i < bitmap->rows; i++) {
    for (int j = 0; j < bitmap->columns; j++) {
      if (bitmap->matrix[i][j]) {
        temp.x = i;
        temp.y = j;
        temp.length = 0;

        //hledani dalsich jednicek pred ni
        while ((temp.y + temp.length) < bitmap->columns &&
               bitmap->matrix[temp.x][temp.y + temp.length] == 1) {
          temp.endX = temp.x;
          temp.endY = temp.y + temp.length;
          temp.length++;
        }

        if (temp.length > result->length) {
          *result = temp;
        }
      }
    }
  }
}

//metoda na nalezeni nejvetsi horizontalni cary
//prochazi matici a na 1 pocita dalsi jednicky pod ni
void findVline(Bitmap *bitmap,Shape *result) {
  Shape temp = {0, 0, 0, 0, 0}; // ponocny Shape pro ukladani vysledku

  //prochazeni matice
  for (int i = 0; i < bitmap->rows; i++) {
    for (int j = 0; j < bitmap->columns; j++) {
      if (bitmap->matrix[i][j]) {
        temp.x = i;
        temp.y = j;
        temp.length = 0;

        //pocita jednicky pod ni
        while ((temp.x + temp.length < bitmap->rows) &&
               bitmap->matrix[temp.x + temp.length][temp.y] == 1) {
          temp.endX = temp.x + temp.length;
          temp.endY = temp.y;
          temp.length++;
        }

        if (temp.length > result->length) {
          *result = temp;
        }
      }
    }
  }
}

//hledani nejvetsiho ctverce
//prochazi matici a na 1 kontroluje delku leve a horni strany ctverce
//vybere mensi a prochazi zda je ctverec
//pri nalezeni ctverce ulozi jeho souradnice a delku
//mensi ctverce se neprochazi
void findSquare(Bitmap *bitmap, Shape *result) {
  //prochazeni matice
  for (int i = 0; i < bitmap->rows; i++) {
    for (int j = 0; j < bitmap->columns; j++) {
      if (bitmap->matrix[i][j]) { // pokud je na pozici 1 tak
        
        int sizeOfSquare = 0;
        int sizeOfTopRow = 0;
        int sizeOfLeftRow = 0;

        //pocita jednicky v hornim radku
        while ((i + sizeOfTopRow) < bitmap->rows && bitmap->matrix[i + sizeOfTopRow][j]) {
          sizeOfTopRow++;
        }
        //pocita jednicky v leve strane
        while ((j + sizeOfLeftRow) < bitmap->columns && bitmap->matrix[i][j + sizeOfLeftRow]) {
          sizeOfLeftRow++;
        }

        //vybere mensi z delky leve a horni strany
        sizeOfSquare = sizeOfTopRow < sizeOfLeftRow ? sizeOfTopRow : sizeOfLeftRow;

        //prochazi od nejvetsiho mozneho ctverce po nejmensi
        for (int k = sizeOfSquare; k > result->length; k--) {
          //ulozeni souradnic ctverce
          int startX = i;
          int startY = j;
          int endX = i + k - 1;
          int endY = j + k - 1;

          bool isSquare = true; // predpoklad ze je ctverec

          //kontrola leve a prave strany ctverce
          for (int column = endY; column >= startY; column--) {
            if (!bitmap->matrix[startX][column] || !bitmap->matrix[endX][column]) {
              isSquare = false; 
              break;
            }
          }

          //kontrola horni a dolni strany ctverce
          for (int row = endX; row >= startX && isSquare; row--) {
            if (!bitmap->matrix[row][startY] || !bitmap->matrix[row][endY]) {
              isSquare = false;
              break;
            }
          }

          //pokud je ctverec ulozi jeho souradnice a delku
          if (isSquare) {
            result->x = startX;
            result->y = startY;
            result->endX = endX;
            result->endY = endY;
            result->length = k;
            break;
          }
        }
      }
    }
  }
}

//kontrola poctu argumentu a zda je argument validni
int argumentCheck(int argc, char *argument) {
  if (argc < 2) {
    fprintf(stderr, "Too few arguments\n"
                    "To find out how to use this program, use ./figsearch --help\n");
    return INVALID;
  }

  if (argument == NULL) {
    printf("No argument given\n");
    return INVALID;
  } else if (strcmp(argument, "hline") == 0) {
    return HLINE;
  } else if (strcmp(argument, "vline") == 0) {
    return VLINE;
  } else if (strcmp(argument, "square") == 0) {
    return SQUARE;
  } else if (strcmp(argument, "--help") == 0) {
    return HELP;
  } else if (strcmp(argument, "test") == 0) {
    return TEST;
  } else {
    fprintf(stderr, "Invalid argument\n");
    return INVALID;
  }
}

//kontrola a ulozeni dimenzi matice
int checkAndSaveMatrixDimensions(Bitmap *bitmap, FILE *file) {
  int dimensionsMax = 2;
  int dimensions[dimensionsMax];
  int dimensionCount = 0; 
  char c;

  //nacteni 2D rozmeru
  while ((c = fgetc(file)) != EOF) {
    if (c>'0' && c<='9') {
      int number = 0;

      //nacteni rozmeru napr. 5000 = 5*10^3 + 0*10^2 + 0*10^1 + 0*10^0
      while (isdigit(c)) {
        number = number * 10 + (c - '0');
        c = fgetc(file);
      }

      dimensions[dimensionCount++] = number; // zvyseni na dalsi dimenzi

      if (dimensionCount == dimensionsMax) { // pokud je nacteno 2 dimenze
        break;
      }
    }
    else if(!isspace(c)) { // jakykoliv jiny znak nez cislo a bily znak
      fprintf(stderr, "Invalid\n");
      return INVALID;
    }
  }

  //ulozeni rozmeru matice
  bitmap->rows = dimensions[0];
  bitmap->columns = dimensions[1];

  bitmap->matrix = malloc(bitmap->rows * sizeof(bool *)); //alokovani pameti pro radky
  if (bitmap->matrix == NULL) {
    fprintf(stderr, "Memory allocation failed. Rows\n");
    return INVALID;
  }

  for (int i = 0; i < bitmap->rows; i++) {
    bitmap->matrix[i] = calloc(bitmap->columns, sizeof(bool)); //alokovani pameti pro sloupce
    if (bitmap->matrix[i] == NULL) {
      fprintf(stderr, "Memory allocation failed. Columns\n");
      return INVALID;
    }
  }

  return VALID;
}

//nacteni matice z souboru
int loadFileIntoMatrix(Bitmap *bitmap, FILE *file) {
  char c;
  char previous = ' ';
  int actualRow = 0, actualColumn = 0, valueCount = 0;
  int valueCuontMax = bitmap->rows * bitmap->columns; //maximalni pocet hodnot
  while ((c = fgetc(file)) != EOF) {
    if ((c == '0' || c == '1') && (isspace(previous))) { // matice by mela obsahovat pouze 0 a 1
      if (valueCount >= valueCuontMax) { // pokud je nacteno vice hodnot nez je v matici
        fprintf(stderr, "Invalid\n");
        return INVALID;
      }

      bool value = c - '0'; // prevedeni na true/false
      (bitmap->matrix)[actualRow][actualColumn] = value; // ulozi se
      previous = value;
      actualColumn++; // zveda se pocet sloupcu a nactenych hodnot
      valueCount++;

      if (actualColumn == bitmap->columns) { // zvyseni radku a nulovani sloupcu
        actualColumn = 0;
        actualRow++;
      }
    }else if (isspace(c)) { //jakykoliv jiny znak nez bily zna
      previous = c;
    } else { //jakykoliv jiny znak nez bily
      fprintf(stderr, "Invalid\n");
      return INVALID;
    }
  }
  return VALID;
}

//inicializace matice
int initializeMatrix(Bitmap *bitmap) {
  FILE *file = fopen(bitmap->filename, "r"); // otevreni souboru
  if (file == NULL) { // pokud se nepodari otevrit soubor
    fprintf(stderr, "Failed to open file: %s\n", bitmap->filename);
    return INVALID;
  }

  if (checkAndSaveMatrixDimensions(bitmap, file) == INVALID) { //kontrola a ulozeni dimenzi matice
    fclose(file);
    return INVALID;
  }

  if(loadFileIntoMatrix(bitmap, file) == INVALID) { //nacteni matice z souboru
    fclose(file);
    return INVALID;
  }

  fclose(file);
  return 0;
}

void printHelp() { // vypis napovedy
  printf("Usage: figsearch [OPTION] [FILE]\n");
  printf("Options:\n");
  printf("  hline\n");
  printf("  vline\n");
  printf("  square\n");
}


//vyhodnoceni vybraneho pouziti
void optionHandler(int *option, Bitmap *matrix) {
  Shape result = {0, 0, 0, 0, INVALID}; // vysledek, inicializace na neplatnou hodnotu pro pripad NOT FOUND

  switch (*option) {
  case HLINE:
    findHline(matrix,&result);
    break;
  case VLINE:
    findVline(matrix,&result);
    break;
  case SQUARE:
    findSquare(matrix,&result);
    break;
  case TEST:
    if (!(initializeMatrix(matrix) == INVALID)) {
      printf("Valid\n");
    }
    break;
  default:
    break;
  }
  if(*option != TEST) printCoordinatesOfShape(&result);
}

int main(int argc, char *argv[]) {
  //inicializace struktury Bitmapy
  Bitmap bitmap = {NULL, 0, 0, argv[FILENAME_INDEX]};

  //zjisteni vybraneho pouziti
  int option = argumentCheck(argc, argv[ARGUMENT_OPTION_INDEX]);

  if (option < 0) { // pokud je argument neplatny
    return INVALID;
  } else if (option == HELP) { // pokud je argument --help
    printHelp();
  } else {
    if (initializeMatrix(&bitmap) != INVALID) { // pokud se podari inicializovat matici
      optionHandler(&option, &bitmap); // vyhodnoceni vybraneho pouziti
    }
    else {
      return INVALID;
    }
  }

  // Free alokovane pameti
  for (int i = 0; i < bitmap.rows; i++) {
    free(bitmap.matrix[i]);
  }
  free(bitmap.matrix);

  return 0;
}