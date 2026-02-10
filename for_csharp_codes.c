/*
 * Lexical Analyzer for C# Programming Language
 * This C program reads C# source code and breaks it into tokens
 * Performs preprocessing, comment removal, and tokenization for C# syntax
 */

#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

// Function to check if a given string is a C# keyword
int iskeyword(char *str)
{
 // Array of all C# keywords (including contextual keywords)
 // C# has 77+ reserved keywords
 char *keys[] = {
"abstract", "as", "base", "bool", "break", "byte", "case", "catch", "char", 
"checked", "class", "const", "continue", "decimal", "default", "delegate", 
"do", "double", "else", "enum", "event", "explicit", "extern", "false", 
"finally", "fixed", "float", "for", "foreach", "goto", "if", "implicit", 
"in", "int", "interface", "internal", "is", "lock", "long", "namespace", 
"new", "null", "object", "operator", "out", "override", "params", "private", 
"protected", "public", "readonly", "ref", "return", "sbyte", "sealed", 
"short", "sizeof", "stackalloc", "static", "string", "struct", "switch", 
"this", "throw", "true", "try", "typeof", "uint", "ulong", "unchecked", 
"unsafe", "ushort", "using", "virtual", "void", "volatile", "while",
"async", "await", "var", "dynamic", "get", "set", "value", "yield"
};
 // Calculate number of keywords in the array
 int n = sizeof(keys)/sizeof(keys[0]);
 // Compare input string with each keyword
 for(int i = 0; i < n; i++)
 if(strcmp(keys[i], str) == 0)
 return 1; // Found - it's a keyword
 return 0; // Not found - it's not a keyword
}

// Token structure to store token type, row number, and column number
typedef struct {
 char type[20];  // Token type (keyword, id, num, str, operator, etc.)
  int row;       // Line number where token appears
 int column;     // Column number where token starts
} token;

// Global variables to track current position in source file
int row = 1, col = 0;

// Preprocessing function for C#
// C# doesn't have traditional preprocessor directives, but has #region, #if, etc.
// For simplicity, we'll remove lines starting with #
void preprocess(const char *inputFile, const char *outputFile)
{
 FILE *fptr1 = fopen(inputFile, "r");  // Open input file for reading
 FILE *fptr2 = fopen(outputFile, "w"); // Open output file for writing
 char ch;
 if (!fptr1 || !fptr2) return; // Error handling for file opening
 
 // Read character by character from input file
 while ((ch = fgetc(fptr1)) != EOF)
 {
 if (ch == '#') // If preprocessor directive found
 // Skip entire line (#region, #if, #endif, etc.)
 while (ch != '\n' && ch != EOF)
 ch = fgetc(fptr1);
 else
 fputc(ch, fptr2); // Copy character to output file
 }
 fclose(fptr1);
 fclose(fptr2);
}

// Function to remove both single-line (//) and multi-line (/* */) comments
// C# supports XML documentation comments (///) as well, but we treat them as comments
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
 // Handle string literals - don't remove comments inside strings
 // C# supports @"" verbatim strings and $"" interpolated strings
 if (ch == '"' || ch == '@')
 {
 if (ch == '@')
 {
 fputc(ch, out);
 ch = fgetc(in);
 if (ch != '"') 
 {
 fputc(ch, out);
 continue;
 }
 }
 fputc(ch, out); // Write opening quote
 // Copy entire string literal as-is
 while ((ch = fgetc(in)) != EOF)
 {
 fputc(ch, out);
 if (ch == '"') // Found closing quote
 break;
 }
 }
 // Check for potential comment start
 else if (ch == '/')
 {
 next = fgetc(in); // Check next character
 if (next == '/') // Single-line comment (including ///)
 {
 // Skip until end of line
 while ((ch = fgetc(in)) != '\n' && ch != EOF);
 fputc('\n', out); // Preserve line break
 }
 else if (next == '*') // Multi-line comment start
 {
 // Skip until */ is found
 while ((ch = fgetc(in)) != EOF)
 {
 if (ch == '*' && (next = fgetc(in)) == '/') // Comment end
 break;
 }
 }
 else // Not a comment, just division operator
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
 
 // IDENTIFIER / KEYWORD - in C#, can start with letter, underscore, or @
 if (isalpha(ch) || ch == '_' || ch == '@')
 {
 char word[50];
 int i = 0;
 // Skip @ if present (used for verbatim identifiers)
 if (ch == '@')
 {
 ch = fgetc(fp);
 col++;
 }
 // Read all alphanumeric characters and underscores
 while (isalnum(ch) || ch == '_')
 	{
 word[i++] = ch;
 ch = fgetc(fp);
 col++;
 }
 word[i] = '\0'; // Null terminate the string
 // Check if it's a keyword or identifier
 if (iskeyword(word))
 strcpy(t.type, word); // It's a keyword - use keyword name as type
 else
 strcpy(t.type, "id"); // It's an identifier
 return t;
 }
 
 // NUMBER - starts with a digit (supports decimal, hex 0x, binary 0b, suffixes L, F, M, D)
 if (isdigit(ch))
 {
 // Read all consecutive digits, decimal points, and suffixes
 while (isdigit(ch) || ch == '.' || ch == 'x' || ch == 'X' || ch == 'b' || ch == 'B' ||
        ch == 'L' || ch == 'F' || ch == 'f' || ch == 'M' || ch == 'm' || ch == 'D' || ch == 'd' ||
        (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F'))
 {
 ch = fgetc(fp);
 col++;
 }
 strcpy(t.type, "num"); // Token type is number
 return t;
 }

  // STRING LITERAL - enclosed in double quotes
  if (ch == '"')
 {
 char str[1000];
 int i = 0;
 str[i++] = ch; // Store opening quote
 ch = fgetc(fp);
 col++;
 // Read until closing quote or EOF
 while (ch != '"' && ch != EOF)
 {
 str[i++] = ch;
 if (ch == '\n') { row++; col = 0; } // Handle multi-line strings
 ch = fgetc(fp);
 col++;
 }
 if (ch == '"') // Store closing quote
 {
 str[i++] = ch; 
 ch = fgetc(fp);
 col++;
 }
 str[i] = '\0';

 strcpy(t.type, "str"); // Token type is string
 return t;
 }
 
 // OPERATORS AND SPECIAL CHARACTERS
 // Check for two-character operators
 char curr = ch;
 ch = fgetc(fp);
 col++;
 char next = ch;
 
 // Check if current and next form a two-character operator
 // C# operators: ==, ++, --, <=, >=, &&, ||, +=, -=, *=, /=, !=, %=, &=, |=, ^=, <<, >>, =>, ??, ?.
 if ((curr == '=' && next == '=') ||  // Equality
 (curr == '+' && next == '+') ||  // Increment
 (curr == '-' && next == '-') ||  // Decrement
 (curr == '<' && next == '=') ||  // Less than or equal
 (curr == '>' && next == '=') ||  // Greater than or equal
 (curr == '&' && next == '&') ||  // Logical AND
 (curr == '|' && next == '|') ||  // Logical OR
 (curr == '+' && next == '=') ||  // Add assignment
 (curr == '-' && next == '=') ||  // Subtract assignment
 (curr == '*' && next == '=') ||  // Multiply assignment
 (curr == '/' && next == '=') ||  // Divide assignment
 (curr == '!' && next == '=') ||  // Not equal
 (curr == '%' && next == '=') ||  // Modulo assignment
 (curr == '&' && next == '=') ||  // Bitwise AND assignment
 (curr == '|' && next == '=') ||  // Bitwise OR assignment
 (curr == '^' && next == '=') ||  // Bitwise XOR assignment
 (curr == '<' && next == '<') ||  // Left shift
 (curr == '>' && next == '>') ||  // Right shift
 (curr == '=' && next == '>') ||  // Lambda arrow
 (curr == '?' && next == '?') ||  // Null coalescing
 (curr == '?' && next == '.'))    // Null conditional
 {
 // Two-character operator found
 t.type[0] = curr;
 t.type[1] = next;
 t.type[2] = '\0';
 ch = fgetc(fp); // Advance past second character
 col++;
 }
 else
 {
 // Single-character operator or punctuation
 t.type[0] = curr;
 t.type[1] = '\0';
 }
 return t;
}

// Main function - orchestrates the entire lexical analysis process for C#
int main()
{
 FILE *fp;
 int count = 0;
 
 // Step 1: Remove preprocessor directives from sample.cs
 preprocess("sample.cs", "Q1Out.cs");
 
 // Step 2: Remove comments from the preprocessed file
 removeComments("Q1Out.cs", "Q2Out.cs"); 
 
 // Step 3: Open the cleaned file for tokenization
 fp = fopen("Q2Out.cs", "r");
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
