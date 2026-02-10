/*
 * Lexical Analyzer for HTML (HyperText Markup Language)
 * This C program reads HTML source code and breaks it into tokens
 * Performs preprocessing, comment removal, and tokenization for HTML syntax
 * HTML is a markup language with tags, attributes, and text content
 */

#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

// Function to check if a given string is an HTML tag
int iskeyword(char *str)
{
 // Array of common HTML tags (HTML5 elements)
 char *keys[] = {
"html", "head", "body", "title", "meta", "link", "script", "style",
"div", "span", "p", "h1", "h2", "h3", "h4", "h5", "h6",
"a", "img", "ul", "ol", "li", "table", "tr", "td", "th", "thead", "tbody",
"form", "input", "button", "select", "option", "textarea", "label",
"header", "footer", "nav", "section", "article", "aside", "main",
"br", "hr", "pre", "code", "blockquote", "strong", "em", "i", "b",
"iframe", "video", "audio", "source", "canvas", "svg",
"!DOCTYPE", "!--", "xml"
};
 // Calculate number of tags in the array
 int n = sizeof(keys)/sizeof(keys[0]);
 // Compare input string with each tag (case-insensitive for HTML)
 for(int i = 0; i < n; i++)
 if(strcasecmp(keys[i], str) == 0)
 return 1; // Found - it's an HTML tag
 return 0; // Not found - it's not a tag
}

// Token structure to store token type, row number, and column number
typedef struct {
 char type[20];  // Token type (tag, attr, text, etc.)
  int row;       // Line number where token appears
 int column;     // Column number where token starts
} token;

// Global variables to track current position in source file
int row = 1, col = 0;

// Preprocessing function for HTML
// HTML doesn't have preprocessor directives, so just copy the file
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

// Function to remove HTML comments (<!-- -->)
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
 // Check for HTML comment start <!--
 if (ch == '<')
 {
 char next1 = fgetc(in);
 if (next1 == '!')
 {
 char next2 = fgetc(in);
 char next3 = fgetc(in);
 // Check if it's <!--
 if (next2 == '-' && next3 == '-')
 {
 // Skip until --> is found
 char prev1 = ' ', prev2 = ' ';
 while ((ch = fgetc(in)) != EOF)
 {
 if (prev1 == '-' && prev2 == '-' && ch == '>')
 break;
 prev1 = prev2;
 prev2 = ch;
 }
 }
 else
 {
 // Not a comment, write what we read
 fputc('<', out);
 fputc(next1, out);
 fputc(next2, out);
 fputc(next3, out);
 }
 }
 else
 {
 fputc(ch, out);
 fputc(next1, out);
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
 
 // Skip whitespace for tags, but preserve it for text content
 while (isspace(ch) && ch != '\n')
 {
 ch = fgetc(fp);
 col++;
 }
 
 if (ch == '\n')
 {
 row++;
 col = 0;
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
 
 // HTML TAG - starts with <
 if (ch == '<')
 {
 char tag[50];
 int i = 0;
 tag[i++] = ch; // Store <
 ch = fgetc(fp);
 col++;
 
 // Check for closing tag
 if (ch == '/')
 {
 tag[i++] = ch;
 ch = fgetc(fp);
 col++;
 }
 
 // Read tag name
 while (isalnum(ch) || ch == '!' || ch == '-')
 {
 tag[i++] = ch;
 ch = fgetc(fp);
 col++;
 }
 
 // Skip attributes and read until >
 while (ch != '>' && ch != EOF)
 {
 ch = fgetc(fp);
 col++;
 }
 
 if (ch == '>')
 {
 ch = fgetc(fp); // Move past >
 col++;
 }
 
 tag[i] = '\0';
 strcpy(t.type, "tag"); // Token type is HTML tag
 return t;
 }
 
 // ATTRIBUTE or TEXT CONTENT
 if (isalpha(ch) || ch == '_')
 {
 char word[50];
 int i = 0;
 // Read all alphanumeric characters and hyphens
 while (isalnum(ch) || ch == '_' || ch == '-')
 	{
 word[i++] = ch;
 ch = fgetc(fp);
 col++;
 }
 word[i] = '\0';
 strcpy(t.type, "text"); // Token type is text/attribute
 return t;
 }
 
 // STRING LITERAL - attribute values in quotes
 if (ch == '"' || ch == '\'')
 {
 char str[1000];
 int i = 0;
 char quote = ch;
 str[i++] = ch; // Store opening quote
 ch = fgetc(fp);
 col++;
 // Read until closing quote or EOF
 while (ch != quote && ch != EOF)
 {
 str[i++] = ch;
 if (ch == '\n') { row++; col = 0; }
 ch = fgetc(fp);
 col++;
 }
 if (ch == quote)
 {
 str[i++] = ch; 
 ch = fgetc(fp);
 col++;
 }
 str[i] = '\0';

 strcpy(t.type, "str"); // Token type is string
 return t;
 }
 
 // SPECIAL CHARACTERS (=, /, etc.)
 char curr = ch;
 ch = fgetc(fp);
 col++;
 
 t.type[0] = curr;
 t.type[1] = '\0';
 
 return t;
}

// Main function - orchestrates the entire lexical analysis process for HTML
int main()
{
 FILE *fp;
 int count = 0;
 
 // Step 1: Preprocess HTML file (just copies it)
 preprocess("sample.html", "Q1Out.html");
 
 // Step 2: Remove comments from the preprocessed file
 removeComments("Q1Out.html", "Q2Out.html"); 
 
 // Step 3: Open the cleaned file for tokenization
 fp = fopen("Q2Out.html", "r");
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
