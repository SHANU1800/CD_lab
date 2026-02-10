/*
 * Lexical Analyzer for TypeScript Programming Language
 * This C program reads TypeScript source code and breaks it into tokens
 * Performs preprocessing, comment removal, and tokenization for TypeScript syntax
 * TypeScript is a superset of JavaScript with additional type annotations
 */

#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

// Function to check if a given string is a TypeScript keyword
int iskeyword(char *str)
{
 // Array of all TypeScript keywords (includes JavaScript keywords + TypeScript-specific)
 char *keys[] = {
"break", "case", "catch", "class", "const", "continue", "debugger", "default",
"delete", "do", "else", "export", "extends", "finally", "for", "function",
"if", "import", "in", "instanceof", "let", "new", "return", "static", "super",
"switch", "this", "throw", "try", "typeof", "var", "void", "while", "with",
"yield", "async", "await", "enum", "implements", "interface", "package",
"private", "protected", "public", "null", "true", "false", "undefined",
"NaN", "Infinity",
"abstract", "as", "asserts", "any", "boolean", "constructor", "declare",
"get", "infer", "is", "keyof", "module", "namespace", "never", "readonly",
"require", "number", "object", "set", "string", "symbol", "type", "unique",
"unknown", "from", "global", "bigint", "of"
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

// Preprocessing function for TypeScript
// TypeScript doesn't have preprocessor directives, so just copy the file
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

// Function to remove TypeScript comments (// and /* */)
// Same as JavaScript comment syntax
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
 // Handle string literals - preserve strings with both ", ', and backticks `
 if (ch == '"' || ch == '\'' || ch == '`')
 {
 char quote = ch; // Remember which quote started the string
 fputc(ch, out);  // Write opening quote
 // Copy entire string literal as-is
 while ((ch = fgetc(in)) != EOF)
 {
 fputc(ch, out);
 if (ch == '\\') // Handle escape sequences
 {
 ch = fgetc(in);
 if (ch != EOF) fputc(ch, out);
 }
 else if (ch == quote) // Found matching closing quote
 break;
 }
 }
 // Check for potential comment start
 else if (ch == '/')
 {
 next = fgetc(in); // Check next character
 if (next == '/') // Single-line comment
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
 
 // IDENTIFIER / KEYWORD - in TypeScript, can start with letter, underscore, or $
 if (isalpha(ch) || ch == '_' || ch == '$')
 {
 char word[50];
 int i = 0;
 // Read all alphanumeric characters, underscores, and dollar signs
 while (isalnum(ch) || ch == '_' || ch == '$')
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
 
 // NUMBER - starts with a digit (same as JavaScript)
 if (isdigit(ch))
 {
 // Read all consecutive digits and special characters for numbers
 while (isdigit(ch) || ch == '.' || ch == 'x' || ch == 'X' || ch == 'b' || ch == 'B' ||
        ch == 'o' || ch == 'O' || ch == 'e' || ch == 'E' || ch == 'n' || ch == '+' || ch == '-' ||
        (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F'))
 {
 ch = fgetc(fp);
 col++;
 }
 strcpy(t.type, "num"); // Token type is number
 return t;
 }

  // STRING LITERAL - TypeScript supports ', ", and ` (template literals)
  if (ch == '"' || ch == '\'' || ch == '`')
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
 if (ch == '\\') // Handle escape sequences
 {
 ch = fgetc(fp);
 col++;
 if (ch != EOF) str[i++] = ch;
 }
 if (ch == '\n') { row++; col = 0; } // Handle multi-line strings (template literals)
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
 
 // OPERATORS AND SPECIAL CHARACTERS
 // Check for two-character operators (same as JavaScript plus type annotations)
 char curr = ch;
 ch = fgetc(fp);
 col++;
 char next = ch;
 
 // Check if current and next form a two-character operator
 // TypeScript operators: same as JavaScript plus: :, <, >, |, &, ! for types
 if ((curr == '=' && next == '=') ||  // Equality
 (curr == '!' && next == '=') ||  // Not equal
 (curr == '<' && next == '=') ||  // Less than or equal
 (curr == '>' && next == '=') ||  // Greater than or equal
 (curr == '&' && next == '&') ||  // Logical AND
 (curr == '|' && next == '|') ||  // Logical OR
 (curr == '+' && next == '+') ||  // Increment
 (curr == '-' && next == '-') ||  // Decrement
 (curr == '+' && next == '=') ||  // Add assignment
 (curr == '-' && next == '=') ||  // Subtract assignment
 (curr == '*' && next == '*') ||  // Exponentiation
 (curr == '*' && next == '=') ||  // Multiply assignment
 (curr == '/' && next == '=') ||  // Divide assignment
 (curr == '%' && next == '=') ||  // Modulo assignment
 (curr == '&' && next == '=') ||  // Bitwise AND assignment
 (curr == '|' && next == '=') ||  // Bitwise OR assignment
 (curr == '^' && next == '=') ||  // Bitwise XOR assignment
 (curr == '<' && next == '<') ||  // Left shift
 (curr == '>' && next == '>') ||  // Right shift
 (curr == '=' && next == '>') ||  // Arrow function
 (curr == '?' && next == '?') ||  // Nullish coalescing
 (curr == '?' && next == '.'))    // Optional chaining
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
 // Single-character operator or punctuation (includes : for type annotations)
 t.type[0] = curr;
 t.type[1] = '\0';
 }
 return t;
}

// Main function - orchestrates the entire lexical analysis process for TypeScript
int main()
{
 FILE *fp;
 int count = 0;
 
 // Step 1: Preprocess TypeScript file (just copies it)
 preprocess("sample.ts", "Q1Out.ts");
 
 // Step 2: Remove comments from the preprocessed file
 removeComments("Q1Out.ts", "Q2Out.ts"); 
 
 // Step 3: Open the cleaned file for tokenization
 fp = fopen("Q2Out.ts", "r");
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
