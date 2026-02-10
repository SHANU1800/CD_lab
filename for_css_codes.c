/*
 * Lexical Analyzer for CSS (Cascading Style Sheets)
 * This C program reads CSS source code and breaks it into tokens
 * Performs preprocessing, comment removal, and tokenization for CSS syntax
 */

#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

// Function to check if a given string is a CSS property
int iskeyword(char *str)
{
 // Array of common CSS properties
 char *keys[] = {
"color", "background", "background-color", "background-image", "border",
"border-color", "border-width", "border-style", "border-radius", "margin",
"margin-top", "margin-bottom", "margin-left", "margin-right", "padding",
"padding-top", "padding-bottom", "padding-left", "padding-right",
"width", "height", "max-width", "max-height", "min-width", "min-height",
"display", "position", "top", "bottom", "left", "right", "float", "clear",
"font", "font-family", "font-size", "font-weight", "font-style",
"text-align", "text-decoration", "text-transform", "line-height",
"flex", "flex-direction", "justify-content", "align-items", "grid",
"grid-template-columns", "grid-template-rows", "gap", "overflow",
"opacity", "z-index", "cursor", "transition", "transform", "animation",
"box-shadow", "text-shadow", "content", "visibility", "list-style"
};
 // Calculate number of properties in the array
 int n = sizeof(keys)/sizeof(keys[0]);
 // Compare input string with each property
 for(int i = 0; i < n; i++)
 if(strcmp(keys[i], str) == 0)
 return 1; // Found - it's a CSS property
 return 0; // Not found - it's not a property
}

// Token structure to store token type, row number, and column number
typedef struct {
 char type[20];  // Token type (selector, property, value, etc.)
  int row;       // Line number where token appears
 int column;     // Column number where token starts
} token;

// Global variables to track current position in source file
int row = 1, col = 0;

// Preprocessing function for CSS
// CSS doesn't have preprocessor directives (unless using SASS/LESS), so just copy
void preprocess(const char *inputFile, const char *outputFile)
{
 FILE *fptr1 = fopen(inputFile, "r");  // Open input file for reading
 FILE *fptr2 = fopen(outputFile, "w"); // Open output file for writing
 char ch;
 if (!fptr1 || !fptr2) return; // Error handling for file opening
 
 // Copy all characters from input to output
 while ((ch = fgetc(fptr1)) != EOF)
 {
 fputc(ch, fptr2);
 }
 fclose(fptr1);
 fclose(fptr2);
}

// Function to remove CSS comments (/* */)
// CSS only supports multi-line comments
void removeComments(const char *inputFile, const char *outputFile)
{
 FILE *in = fopen(inputFile, "r");   // Open input file
 FILE *out = fopen(outputFile, "w"); // Open output file
 char ch, next;
 if (!in || !out)
 return; // Error handling
 
 // Process each character
 while ((ch = fgetc(in)) != EOF)
 {
 // Handle string literals - preserve strings (in values)
 if (ch == '"' || ch == '\'')
 {
 char quote = ch; // Remember which quote started the string
 fputc(ch, out);  // Write opening quote
 // Copy entire string literal as-is
 while ((ch = fgetc(in)) != EOF)
 {
 fputc(ch, out);
 if (ch == quote) // Found matching closing quote
 break;
 }
 }
 // Check for comment start /* 
 else if (ch == '/')
 {
 next = fgetc(in); // Check next character
 if (next == '*') // Multi-line comment start
 {
 // Skip until */ is found
 while ((ch = fgetc(in)) != EOF)
 {
 if (ch == '*' && (next = fgetc(in)) == '/') // Comment end
 break;
 }
 }
 else // Not a comment, just division (rare in CSS)
 {
 fputc(ch, out);
 fputc(next, out);
 }
 }
 else
 {
 fputc(ch, out); // Copy character to output
 }
 }
 fclose(in);
 fclose(out);
}

// Main tokenization function - extracts the next token from the file
// Returns a token structure with type, row, and column information
token getNextToken(FILE *fp)
{
 static int ch = ' '; // Static to preserve state between function calls
 token t;
 
 // Skip whitespace characters
 while (isspace(ch))
 {
 if (ch == '\n') { row++; col = 0; } // Track line and column
 ch = fgetc(fp);
 col++;
 }
 
 // Check for end of file
 if (ch == EOF)
 {
 strcpy(t.type, "EOF");
 return t;
 }
 
 // Store current position
 t.row = row;
 t.column = col;
 
 // SELECTOR / PROPERTY / VALUE - can start with letter, #, ., or -
 if (isalpha(ch) || ch == '-' || ch == '#' || ch == '.')
 {
 char word[100];
 int i = 0;
 // Read all alphanumeric characters, hyphens, #, .
 while (isalnum(ch) || ch == '-' || ch == '_' || ch == '#' || ch == '.')
 	{
 word[i++] = ch;
 ch = fgetc(fp);
 col++;
 }
 word[i] = '\0'; // Null terminate the string
 // Check if it's a CSS property or selector/value
 if (iskeyword(word))
 strcpy(t.type, "prop"); // It's a CSS property
 else
 strcpy(t.type, "id");   // It's a selector or value
 return t;
 }
 
 // NUMBER - CSS values (can include units like px, em, %, etc.)
 if (isdigit(ch))
 {
 // Read all consecutive digits, decimal points, and units
 while (isdigit(ch) || ch == '.' || ch == '%' || 
        isalpha(ch)) // Units like px, em, rem, vh, etc.
 {
 ch = fgetc(fp);
 col++;
 }
 strcpy(t.type, "num"); // Token type is number/value
 return t;
 }

  // STRING LITERAL - CSS values in quotes (for fonts, URLs, etc.)
  if (ch == '"' || ch == '\'')
 {
 char str[1000];
 int i = 0;
 char quote = ch; // Remember which quote started the string
 str[i++] = ch;   // Store opening quote
 ch = fgetc(fp);
 col++;
 // Read until matching closing quote or EOF
 while (ch != quote && ch != EOF)
 {
 str[i++] = ch;
 if (ch == '\n') { row++; col = 0; } // Handle multi-line strings
 ch = fgetc(fp);
 col++;
 }
 if (ch == quote) // Store closing quote
 {
 str[i++] = ch; 
 ch = fgetc(fp);
 col++;
 }
 str[i] = '\0';

 strcpy(t.type, "str"); // Token type is string
 return t;
 }
 
 // SPECIAL CHARACTERS - CSS uses {, }, :, ;, ,, (, ), etc.
 char curr = ch;
 ch = fgetc(fp);
 col++;
 
 // Single-character tokens in CSS
 t.type[0] = curr;
 t.type[1] = '\0';
 
 return t;
}

// Main function - orchestrates the entire lexical analysis process for CSS
int main()
{
 FILE *fp;
 int count = 0;
 
 // Step 1: Preprocess CSS file (just copies it)
 preprocess("sample.css", "Q1Out.css");
 
 // Step 2: Remove comments from the preprocessed file
 removeComments("Q1Out.css", "Q2Out.css"); 
 
 // Step 3: Open the cleaned file for tokenization
 fp = fopen("Q2Out.css", "r");
 if (!fp) return 1; // Error: couldn't open file
 
 // Step 4: Extract and print all tokens
 while (1)
 {
 token t = getNextToken(fp);
 if (strcmp(t.type, "EOF") == 0) // End of file reached
 break;
 // Print token in format: <type, row, column>
 printf(" <%s,%d,%d> \t", t.type, t.row, t.column);
 count++;
 if (count % 6 == 0) // Print 6 tokens per line
 printf("\n");
 }
 fclose(fp);
 return 0;
}
