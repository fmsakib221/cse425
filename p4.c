#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAX_VARS 50
#define MAX_LINE 200

typedef struct { char name[30], type[10]; int used; } Var;
Var symTab[MAX_VARS];
int varCnt = 0, lineNo = 1, errors = 0;


int isKeyword(char* t) {
    char* kw[] = {"int","float","char","if","else","for","while","return","printf","scanf","main"};
    for(int i=0;i<11;i++) if(strcmp(t,kw[i])==0) return 1;
    return 0;
}

int isDataType(char* t) {
    return strcmp(t,"int")==0 || strcmp(t,"float")==0 || strcmp(t,"char")==0;
}

int isDeclared(char* n) {
    for(int i=0;i<varCnt;i++)
        if(strcmp(symTab[i].name,n)==0) { symTab[i].used=1; return 1; }
    return 0;
}

void addVar(char* n, char* t) {
    if(isDeclared(n)) return;
    strcpy(symTab[varCnt].name,n);
    strcpy(symTab[varCnt].type,t);
    symTab[varCnt].used=0;
    varCnt++;
}


void lexAnalyze(char* line) {
    printf("\nLine %d Tokens:\n",lineNo);
    int i=0, len=strlen(line);
    while(i<len) {
        if(isspace(line[i])) { i++; continue; }
        if(line[i]=='/' && line[i+1]=='/') break;


        if(line[i]=='"') {
            printf("  <STRING, \"");
            i++;
            while(i<len && line[i]!='"') putchar(line[i++]);
            printf("\">\n");
            if(line[i]=='"') i++;
            continue;
        }


        if(isalpha(line[i]) || line[i]=='_') {
            char buf[30]; int j=0;
            while(isalnum(line[i]) || line[i]=='_') buf[j++]=line[i++];
            buf[j]='\0';
            printf(isKeyword(buf)?"  <KEYWORD, %s>\n":"  <ID, %s>\n",buf);
            continue;
        }


        if(isdigit(line[i])) {
            char buf[20]; int j=0;
            while(isdigit(line[i]) || line[i]=='.') buf[j++]=line[i++];
            buf[j]='\0';
            printf("  <NUM, %s>\n",buf);
            continue;
        }

        char ops[][3]={"++","--","+=","-=","*=","/=","==","!=","<=",">=","&&","||"};
        int found=0;
        for(int k=0;k<12;k++) {
            if(line[i]==ops[k][0] && line[i+1]==ops[k][1]) {
                printf("  <OP, %s>\n",ops[k]);
                i+=2; found=1; break;
            }
        }
        if(found) continue;

        if(strchr("+-*/%=<>!&|",line[i])) {
            printf("  <OP, %c>\n",line[i]); i++; continue;
        }

        if(strchr(";,{}()[]",line[i])) {
            printf("  <DELIM, %c>\n",line[i]); i++; continue;
        }

        i++;
    }
}


int checkSyntax(char* line) {
    int p=0,b=0,s=0;
    int inStr=0, inChar=0;

    for(int i=0;line[i];i++) {
        if(line[i]=='"' && (i==0||line[i-1]!='\\')) inStr=!inStr;
        if(line[i]=='\'' && (i==0||line[i-1]!='\\')) inChar=!inChar;

        if(!inStr && !inChar) {
            if(line[i]=='(') p++;
            else if(line[i]==')') p--;
            else if(line[i]=='{') b++;
            else if(line[i]=='}') b--;
            else if(line[i]=='[') s++;
            else if(line[i]==']') s--;


            if(p<0){printf("Syntax Error: Extra ) at line %d\n",lineNo);return 0;}
            if(b<0){printf("Syntax Error: Extra } at line %d\n",lineNo);return 0;}
            if(s<0){printf("Syntax Error: Extra ] at line %d\n",lineNo);return 0;}


            if(strchr("+-*/%=<>!&|",line[i]) && strchr("+-*/%=<>!&|",line[i+1])) {
                char op[3]={line[i],line[i+1],'\0'};
                int valid=0;
                char* validOps[]={"++","--","+=","-=","*=","/=","==","!=","<=",">=","&&","||"};
                for(int j=0;j<12;j++) if(strcmp(op,validOps[j])==0) {valid=1;break;}
                if(!valid){printf("Syntax Error: Bad op %s at line %d\n",op,lineNo);return 0;}
            }
        }
    }


    if(p>0){printf("Syntax Error: Missing ) at line %d\n",lineNo);return 0;}
    if(b>0){printf("Syntax Error: Missing } at line %d\n",lineNo);return 0;}
    if(s>0){printf("Syntax Error: Missing ] at line %d\n",lineNo);return 0;}


    char last=line[strlen(line)-2];
    if(last!=';' && last!='{' && last!='}' &&
       !strstr(line,"#include") && !strstr(line,"if") &&
       !strstr(line,"for") && !strstr(line,"while") &&
       !strstr(line,"else") && !strstr(line,"printf") &&
       !strstr(line,"scanf") && !strstr(line,"return")) {
        printf("Syntax Warning: Missing ; at line %d?\n",lineNo);
    }

    return 1;
}


int checkSemantic(char* line) {

    if(strstr(line,"int ") || strstr(line,"float ") || strstr(line,"char ")) {
        char type[10], vars[100];
        if(sscanf(line,"%s %[^;]",type,vars)==2) {
            if(isDataType(type)) {
                char* tok=strtok(vars,",");
                while(tok) {

                    while(*tok==' ' || *tok=='\t') tok++;
                    char name[30]; int j=0;
                    for(int i=0;tok[i] && tok[i]!='=' && tok[i]!=' ' && tok[i]!='[';i++)
                        name[j++]=tok[i];
                    name[j]='\0';
                    if(strlen(name)>0) addVar(name,type);
                    tok=strtok(NULL,",");
                }
            }
        }
    }


    char copy[MAX_LINE];
    strcpy(copy,line);
    char* tok=strtok(copy," \t\n;,(){}[]+-*/%=&|<>!");
    while(tok) {

        if(!isalpha(tok[0]) && tok[0]!='_') {
            tok=strtok(NULL," \t\n;,(){}[]+-*/%=&|<>!");
            continue;
        }


        if(isKeyword(tok) || isDataType(tok) || isdigit(tok[0])) {
            tok=strtok(NULL," \t\n;,(){}[]+-*/%=&|<>!");
            continue;
        }


        char* paren=strstr(line,tok);
        if(paren) {
            char* after=paren+strlen(tok);
            while(*after && isspace(*after)) after++;
            if(*after=='(') {
                tok=strtok(NULL," \t\n;,(){}[]+-*/%=&|<>!");
                continue;
            }
        }


        if(!isDeclared(tok)) {
            printf("Semantic Error: '%s' not declared (line %d)\n",tok,lineNo);
            return 0;
        }

        tok=strtok(NULL," \t\n;,(){}[]+-*/%=&|<>!");
    }


    if(strstr(line,"printf") || strstr(line,"scanf")) {
        char* q1=strchr(line,'"');
        if(q1) {
            char* q2=strchr(q1+1,'"');
            if(q2) {
                int spec=0;
                for(char* p=q1;p<q2;p++) if(*p=='%' && p+1<q2 && p[-1]!='%') spec++;


                if(q2<line+strlen(line)-2) {
                    int args=0;
                    char* comma=strchr(q2,',');
                    while(comma) { args++; comma=strchr(comma+1,','); }
                    if(args!=spec) printf("Semantic Warning: %d%% but %d args at line %d\n",spec,args,lineNo);
                }
            }
        }
    }

    return 1;
}


void showSymTab() {
    printf("\n=== Symbol Table ===\n");
    printf("Name\tType\tUsed\n");
    printf("----------------\n");
    for(int i=0;i<varCnt;i++)
        printf("%s\t%s\t%s\n",symTab[i].name,symTab[i].type,symTab[i].used?"Yes":"No");
}


int main() {
    char line[MAX_LINE];
    printf("Enter C code (END to stop):\n");

    while(1) {
        fgets(line,sizeof(line),stdin);
        if(strncmp(line,"END",3)==0) break;
        if(strlen(line)<=1) continue;

        printf("\n=== Line %d ===\n",lineNo);


        lexAnalyze(line);


        if(!checkSyntax(line)) {
            errors++; lineNo++; continue;
        }


        if(!checkSemantic(line)) errors++;

        lineNo++;
    }

    showSymTab();
    printf("\n%s with %d error(s)\n",errors==0?"SUCCESS":"FAILURE",errors);

    return 0;
}
