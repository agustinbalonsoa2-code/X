#include "x.h"
#include <assert.h>
int main(void) {
  Token *t = tokenize(&(Source){
      "<test>", "/* a */var x=12;// end\n x!=2 && true \"ab\\n\"", 0});
  int expected[] = {VAR, ID,  '=', NUM,  ';',    ID,
                    NE,  NUM, AND, TRUE, STRING, END};
  for (size_t i = 0; i < sizeof expected / sizeof *expected; i++, t = t->next) {
    assert(t->kind == expected[i]);
    if (t->kind == STRING)
      assert(!strcmp(t->text, "ab\n"));
  }
  puts("lexer OK");
  Node *p = parse(
      tokenize(&(Source){"<test>", "func main(): i32 {return 2+3*4;}", 0}),
      NULL);
  Node *sum = p->b->a->a;
  assert(sum->kind == '+' && sum->b->kind == '*');
  puts("parser OK");
  analyze(p, true, X86_64_LINUX);
  assert(sum->type == I32);
  puts("semantic OK");
  Inst *ir = lower(p);
  assert(ir->op == FRAME && ir->dst == 3);
  dump_ir(stdout, ir);
  FILE *out = fopen("build/unit.asm", "w");
  assert(out);
  generate(out, ir);
  assert(!fclose(out));
}
