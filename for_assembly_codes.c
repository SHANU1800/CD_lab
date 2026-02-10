/*
 * Lexical Analyzer for Assembly Language (x86/x64)
 * This C program reads Assembly source code and breaks it into tokens
 * Performs preprocessing, comment removal, and tokenization for Assembly syntax
 */

#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

// Function to check if a given string is an Assembly instruction/directive
int iskeyword(char *str)
{
 // Array of common x86/x64 Assembly instructions and directives
 // Includes data movement, arithmetic, logic, control flow, and assembler directives
 char *keys[] = {
"mov", "add", "sub", "mul", "div", "inc", "dec", "and", "or", "xor", "not",
"push", "pop", "call", "ret", "jmp", "je", "jne", "jz", "jnz", "jg", "jl",
"cmp", "test", "lea", "int", "nop", "hlt", "syscall", "sysenter", "sysexit",
"section", "global", "extern", "db", "dw", "dd", "dq", "resb", "resw", "resd",
"equ", "times", "segment", "org", "bits", "use16", "use32", "use64",
"eax", "ebx", "ecx", "edx", "esi", "edi", "esp", "ebp", 
"rax", "rbx", "rcx", "rdx", "rsi", "rdi", "rsp", "rbp"
};
 // Calculate number of keywords in the array
 int n = sizeof(keys)/sizeof(keys[0]);
 // Compare input string with each keyword (case-insensitive for assembly)
 for(int i = 0; i < n; i++)
 if(strcasecmp(keys[i], str) == 0) // Use strcasecmp for case-insensitive
 return 1; // Found - it's a keyword/instruction
 return 0; // Not found - it's a label or identifier
}

// Token structure to store token type, row number, and column number
typedef struct {
 char type[20];  // Token type (instruction, label, register, number, etc.)
  int row;       // Line number where token appears
 int column;     // Column number where token starts
} token;

// Global variables to track current position in source file
int row = 1, col = 0;

// Preprocessing function for Assembly
// Assembly doesn't have preprocessor directives like C, just copy the file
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

// Function to remove Assembly comments (semicolon comments)
// Assembly uses ; for single-line comments
void removeComments(const char *inputFile, const char *outputFile)
{
 FILE *in = fopen(inputFile, "r");   // Open input file
 FILE *out = fopen(outputFile, "w"); // Open output file
 char ch;
 if (!in || !out)
 return; // Error handling
 
 // Process each character
 while ((ch = fgetc(in)) != EOF)
 {
 // Handle string literals - preserve strings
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
 else if (ch == ';') // Assembly comment starts with semicolon
 {
 // Skip until end of line
 while ((ch = fgetc(in)) != '\n' && ch != EOF);
 fputc('\n', out); // Preserve line break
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
 
 // IDENTIFIER / INSTRUCTION / REGISTER - can start with letter or underscore
 if (isalpha(ch) || ch == '_' || ch == '.')
 {
 char word[50];
 int i = 0;
 // Read all alphanumeric characters and underscores
 while (isalnum(ch) || ch == '_' || ch == '.')
 	{
 word[i++] = ch;
 ch = fgetc(fp);
 col++;
 }
 word[i] = '\0'; // Null terminate the string
 // Check if it's an instruction/register or identifier
 if (iskeyword(word))
 strcpy(t.type, "inst"); // It's an instruction/register
 else
 strcpy(t.type, "id");   // It's a label or identifier
 return t;
 }
 
 // NUMBER - starts with a digit (can be hex 0x, binary 0b, or decimal)
 if (isdigit(ch))
 {
 // Read all consecutive digits and 'x' for hex
 while (isdigit(ch) || ch == 'x' || ch == 'X' || ch == 'h' || ch == 'H' || 
        (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F'))
 {
 ch = fgetc(fp);
 col++;
 }
 strcpy(t.type, "num"); // Token type is number
 return t;
 }

  // STRING LITERAL - Assembly supports both single and double quotes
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
 
 // OPERATORS AND SPECIAL CHARACTERS
 // Assembly uses brackets [], commas, colons, etc.
 char curr = ch;
 ch = fgetc(fp);
 col++;
 
 // Single-character tokens in Assembly
 t.type[0] = curr;
 t.type[1] = '\0';
 
 return t;
}

// Main function - orchestrates the entire lexical analysis process for Assembly
int main()
{
 FILE *fp;
 int count = 0;
 
 // Step 1: Preprocess Assembly file (just copies it)
 preprocess("sample.asm", "Q1Out.asm");
 
 // Step 2: Remove comments from the preprocessed file
 removeComments("Q1Out.asm", "Q2Out.asm"); 
 
 // Step 3: Open the cleaned file for tokenization
 fp = fopen("Q2Out.asm", "r");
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
