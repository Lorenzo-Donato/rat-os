/* The Story, the Catalog and what the VM counts of a solution. */
#include <string.h>

#include "core/catalog.h"
#include "core/files.h"
#include "core/mission.h"
#include "core/saves.h"
#include "progress/save_files.h"
#include "story/story.h"
#include "test.h"
#include "player_tests.h"
#include "vm/vm.h"

void test_cp_catalog(void)
{
    static const struct {
        const char *id, *source;
    } sols[] = {
        {"cp_two_sum",
        "#include <stdio.h>\nint main(void){int n=ler(),t=ler(),a[24];for(int i=0;i<n;i++)a[i]=ler();"
        "for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)if(a[i]+a[j]==t){printf(\"%d %d\\n\",i,j);return 0;}"
        "printf(\"-1 -1\\n\");return 0;}\n"},
        {"cp_stock",
        "#include <stdio.h>\nint main(void){int n=ler(),low=ler(),best=0;for(int i=1;i<n;i++){int p=ler();"
        "if(p-low>best)best=p-low;if(p<low)low=p;}printf(\"%d\\n\",best);return 0;}\n"},
        {"cp_parens",
        "#include <stdio.h>\nint main(void){int n=ler(),s[24],top=0;for(int i=0;i<n;i++){int t=ler();"
        "if(t>0)s[top++]=t;else{if(top==0||s[top-1]!=-t){printf(\"0\\n\");return 0;}top--;}}"
        "printf(\"%d\\n\",top==0?1:0);return 0;}\n"},
        {"cp_bsearch",
        "#include <stdio.h>\nint main(void){int n=ler(),t=ler(),a[24];for(int i=0;i<n;i++)a[i]=ler();"
        "int lo=0,hi=n-1;while(lo<=hi){int m=lo+(hi-lo)/2;if(a[m]==t){printf(\"%d\\n\",m);return 0;}"
        "if(a[m]<t)lo=m+1;else hi=m-1;}printf(\"-1\\n\");return 0;}\n"},
        {"cp_kadane",
        "#include <stdio.h>\nint main(void){int n=ler(),cur=ler(),best=cur;for(int i=1;i<n;i++){int x=ler();"
        "cur=cur+x>x?cur+x:x;if(cur>best)best=cur;}printf(\"%d\\n\",best);return 0;}\n"},
        {"cp_single",
        "#include <stdio.h>\nint main(void){int n=ler(),x=0;for(int i=0;i<n;i++)x^=ler();printf(\"%d\\n\",x);return 0;}\n"},
        {"cp_stairs",
        "#include <stdio.h>\nint main(void){int n=ler(),a=1,b=1;for(int i=2;i<=n;i++){int c=a+b;a=b;b=c;}"
        "printf(\"%d\\n\",b);return 0;}\n"},
        {"cp_move_zeros",
        "#include <stdio.h>\nint main(void){int n=ler(),a[24],pos=0;for(int i=0;i<n;i++){int x=ler();if(x!=0)a[pos++]=x;}"
        "while(pos<n)a[pos++]=0;for(int i=0;i<n;i++)printf(\"%d%c\",a[i],i+1==n?'\\n':' ');return 0;}\n"},
        {"cp_water",
        "#include <stdio.h>\nint main(void){int n=ler(),h[24];for(int i=0;i<n;i++)h[i]=ler();"
        "int l=0,r=n-1,best=0;while(l<r){int mn=h[l]<h[r]?h[l]:h[r];int ar=mn*(r-l);if(ar>best)best=ar;"
        "if(h[l]<h[r])l++;else r--;}printf(\"%d\\n\",best);return 0;}\n"},
        {"cp_prod_except",
        "#include <stdio.h>\nint main(void){int n=ler(),a[24],out[24];for(int i=0;i<n;i++)a[i]=ler();"
        "int p=1;for(int i=0;i<n;i++){out[i]=p;p*=a[i];}p=1;for(int i=n-1;i>=0;i--){out[i]*=p;p*=a[i];}"
        "for(int i=0;i<n;i++)printf(\"%d%c\",out[i],i+1==n?'\\n':' ');return 0;}\n"},
        {"cp_robber",
        "#include <stdio.h>\nint main(void){int n=ler(),p2=0,p1=0;for(int i=0;i<n;i++){int t=p2+ler();"
        "int c=t>p1?t:p1;p2=p1;p1=c;}printf(\"%d\\n\",p1);return 0;}\n"},
        {"cp_coins",
        "#include <stdio.h>\nint main(void){int n=ler(),amt=ler(),c[8],dp[64];for(int i=0;i<n;i++)c[i]=ler();"
        "for(int a=0;a<=amt;a++)dp[a]=999999;dp[0]=0;for(int a=1;a<=amt;a++)for(int i=0;i<n;i++)"
        "if(c[i]<=a&&dp[a-c[i]]+1<dp[a])dp[a]=dp[a-c[i]]+1;printf(\"%d\\n\",dp[amt]>=999999?-1:dp[amt]);return 0;}\n"},
        {"cp_lis",
        "#include <stdio.h>\nint main(void){int n=ler(),a[24],dp[24],best=0;for(int i=0;i<n;i++)a[i]=ler();"
        "for(int i=0;i<n;i++){dp[i]=1;for(int j=0;j<i;j++)if(a[j]<a[i]&&dp[j]+1>dp[i])dp[i]=dp[j]+1;"
        "if(dp[i]>best)best=dp[i];}printf(\"%d\\n\",best);return 0;}\n"},
        {"cp_jump",
        "#include <stdio.h>\nint main(void){int n=ler(),reach=0;for(int i=0;i<n;i++){int j=ler();"
        "if(i>reach){printf(\"0\\n\");return 0;}if(i+j>reach)reach=i+j;}printf(\"1\\n\");return 0;}\n"},
        {"cp_subarray_k",
        "#include <stdio.h>\nint main(void){int n=ler(),k=ler(),a[24],ans=0;for(int i=0;i<n;i++)a[i]=ler();"
        "for(int i=0;i<n;i++){int s=0;for(int j=i;j<n;j++){s+=a[j];if(s==k)ans++;}}printf(\"%d\\n\",ans);return 0;}\n"},
        {"cp_unique_paths",
        "#include <stdio.h>\nint main(void){int m=ler(),n=ler(),dp[16][16];"
        "for(int r=0;r<m;r++)for(int c=0;c<n;c++)dp[r][c]=(r==0||c==0)?1:dp[r-1][c]+dp[r][c-1];"
        "printf(\"%d\\n\",dp[m-1][n-1]);return 0;}\n"},
        {"cp_trap_rain",
        "#include <stdio.h>\nint main(void){int n=ler(),h[24];for(int i=0;i<n;i++)h[i]=ler();"
        "int l=0,r=n-1,lm=0,rm=0,w=0;while(l<r){if(h[l]<h[r]){if(h[l]>=lm)lm=h[l];else w+=lm-h[l];l++;}"
        "else{if(h[r]>=rm)rm=h[r];else w+=rm-h[r];r--;}}printf(\"%d\\n\",w);return 0;}\n"},
        {"cp_edit_dist",
        "#include <stdio.h>\nint main(void){int la=ler(),lb=ler(),a[12],b[12],dp[16][16];"
        "for(int i=0;i<la;i++)a[i]=ler();for(int i=0;i<lb;i++)b[i]=ler();"
        "for(int i=0;i<=la;i++)dp[i][0]=i;for(int j=0;j<=lb;j++)dp[0][j]=j;"
        "for(int i=1;i<=la;i++)for(int j=1;j<=lb;j++){if(a[i-1]==b[j-1])dp[i][j]=dp[i-1][j-1];"
        "else{int m=dp[i-1][j]<dp[i][j-1]?dp[i-1][j]:dp[i][j-1];if(dp[i-1][j-1]<m)m=dp[i-1][j-1];dp[i][j]=1+m;}}"
        "printf(\"%d\\n\",dp[la][lb]);return 0;}\n"},
        {"cp_min_jump",
        "#include <stdio.h>\nint main(void){int n=ler(),a[24];for(int i=0;i<n;i++)a[i]=ler();"
        "int j=0,end=0,far=0;for(int i=0;i<n-1;i++){if(i+a[i]>far)far=i+a[i];if(i==end){j++;end=far;}}"
        "printf(\"%d\\n\",j);return 0;}\n"},
        {"cp_knapsack",
        "#include <stdio.h>\nint main(void){int n=ler(),cap=ler(),dp[32];for(int c=0;c<=cap;c++)dp[c]=0;"
        "for(int i=0;i<n;i++){int w=ler(),v=ler();for(int c=cap;c>=w;c--)if(dp[c-w]+v>dp[c])dp[c]=dp[c-w]+v;}"
        "printf(\"%d\\n\",dp[cap]);return 0;}\n"},
    };
    CHECK(catalog_count() == CATALOG_PROBLEMS);
    int counts[CAT_DIFF_COUNT] = {0};
    for (int i = 0; i < catalog_count(); i++) {
        const CatalogProblem *cp = catalog_at(i);
        CHECK(cp != NULL && catalog_find(cp->mission.id) == i);
        counts[cp->diff]++;
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(drawable(cp->mission.title[lang]));
            CHECK(drawable(cp->mission.brief[lang]));
            CHECK(drawable(cp->mission.hint[lang]));
            CHECK(drawable(cp->example[lang]));
            VmDiag diag;
            CHECK(mission_compiles(&cp->mission, cp->starter_lang[lang], &diag));
        }
    }
    for (size_t i = 0; i < sizeof sols / sizeof sols[0]; i++) {
        const int at = catalog_find(sols[i].id);
        CHECK(at >= 0);
        if (at < 0) continue;
        MissionReport rep;
        mission_check(&catalog_at(at)->mission, sols[i].source, &rep);
        if (rep.status != MISSION_PASSED) {
            fprintf(stderr, "  catalog problem %s failed: status=%d %s\n", sols[i].id, rep.status, rep.feedback);
        }
        CHECK(rep.status == MISSION_PASSED);
    }
    /* Exact 40% Easy / 40% Medium / 20% Hard pyramid */
    int total = 0;
    for (int d = 0; d < CAT_DIFF_COUNT; d++) {
        CHECK(catalog_total(d) == counts[d]);
        total += counts[d];
    }
    CHECK(total == CATALOG_PROBLEMS && catalog_total(-1) == total);
    CHECK(counts[CAT_EASY] * 5 == total * 2 && counts[CAT_MEDIUM] * 5 == total * 2 && counts[CAT_HARD] * 5 == total);

    /* Achievements & persistence */
    for (int i = 0; i < catalog_achievement_count(); i++) {
        const CatalogAchievement *a = catalog_achievement_at(i);
        for (int lang = 0; lang < LANG_COUNT; lang++) {
            CHECK(drawable(a->title[lang]) && drawable(a->desc[lang]));
        }
    }
    CatalogProgress prog;
    memset(&prog, 0, sizeof prog);
    prog.active = -1;
    prog.filter_diff = -1;
    prog.filter_tag = -1;
    for (int i = 0; i < catalog_count(); i++) {
        catalog_record_pass(&prog, i, catalog_at(i)->mission.par - 1);
    }
    CHECK(catalog_solved_count(&prog, -1) == CATALOG_PROBLEMS);
    CHECK(catalog_achievement_unlocked_count(&prog) == CATALOG_ACHIEVEMENTS);
}

void test_new_modes_persistence(void)
{
    /* Verify unified sealed-record persistence, backup recovery, legacy
     * migration, and future-version protection for both Catalog and Story. */
    char path[SAVE_PATH_BYTES];
    char raw[4096];

    CHECK(file_make_dir(player_dir));
    CHECK(saves_init(player_dir, "Antigo", save_file_name));
    for (int i = 0; i < SAVE_SLOTS; i++) {
        saves_delete(i);
    }
    CHECK(saves_create(0, "Persist", 1000));

    /* 1. Catalog sealed save + reload */
    catalog_forget();
    CatalogProgress *cp = catalog_progress();
    catalog_record_pass(cp, 0, 120);
    CHECK(save_file_path("catalogo.dat", path, sizeof path));
    CHECK(file_read_record(path, raw, sizeof raw) && strstr(raw, "#sealed\n# RatOS catalog\nversion 1\n") == raw);

    catalog_forget();
    cp = catalog_progress();
    CHECK(cp->entry[0].solved && cp->entry[0].best_steps == 120 && !cp->incompatible);

    /* 2. Catalog corruption recovers from .bak and flags saves_info()->recovered */
    catalog_record_pass(cp, 1, 95); /* saves once, rotating prob 0 into .bak */
    FILE *f = fopen(path, "wb");
    CHECK(f != NULL);
    if (f != NULL) {
        fputs("#sealed\nCORRUPTED PAYLOAD\n", f);
        fclose(f);
    }
    saves_info()->recovered = false;
    catalog_forget();
    cp = catalog_progress();
    CHECK(cp->entry[0].solved && !cp->entry[1].solved && saves_info()->recovered);

    /* 3. Catalog legacy unsealed file migrates cleanly */
    file_remove_all(path);
    CHECK(file_write(path, "done cp_two_sum 88 1\n"));
    catalog_forget();
    cp = catalog_progress();
    CHECK(cp->entry[0].solved && cp->entry[0].best_steps == 88 && cp->entry[0].under_par);

    /* 4. Catalog future version rejected without overwriting */
    file_remove_all(path);
    CHECK(file_write_record(path, "# RatOS catalog\nversion 99\ndone cp_two_sum 10 1\n"));
    catalog_forget();
    cp = catalog_progress();
    CHECK(cp->incompatible && !cp->entry[0].solved);
    CHECK(!catalog_save()); /* must refuse to overwrite future format */
    CHECK(file_read_record(path, raw, sizeof raw) && strstr(raw, "version 99\n") != NULL);

    /* 5. Story sealed save + reload + backup recovery + future version protection */
    story_forget();
    StoryProgress *sp = story_progress();
    story_record_win(sp, 0, 12, 5);
    CHECK(save_file_path("historia.dat", path, sizeof path));
    CHECK(file_read_record(path, raw, sizeof raw) && strstr(raw, "#sealed\n# RatOS story\nversion 1\n") == raw);

    story_forget();
    sp = story_progress();
    CHECK(sp->cleared == 1 && sp->rec[0].best_turns == 12 && !sp->incompatible);

    story_record_win(sp, 1, 18, 4); /* saves once, rotating cleared=1 into .bak */
    f = fopen(path, "wb");
    CHECK(f != NULL);
    if (f != NULL) {
        fputs("garbage", f);
        fclose(f);
    }
    saves_info()->recovered = false;
    story_forget();
    sp = story_progress();
    CHECK(sp->cleared == 1 && sp->rec[0].best_turns == 12 && saves_info()->recovered);

    file_remove_all(path);
    CHECK(file_write_record(path, "# RatOS story\nversion 99\ncleared 5\n"));
    story_forget();
    sp = story_progress();
    CHECK(sp->incompatible && sp->cleared == 0);
    CHECK(!story_save()); /* must refuse to overwrite future format */
    CHECK(file_read_record(path, raw, sizeof raw) && strstr(raw, "version 99\n") != NULL);

    catalog_forget();
    story_forget();
    saves_delete(0);
    saves_close();
}

void test_facts_stress(void)
{
    /* 1. Deeply nested parentheses + triple nested loops must not blow the stack */
    char deep[4096];
    int pos = snprintf(deep, sizeof deep,
                       "#include <stdio.h>\nint main(void) {\n"
                       "  int x = ");
    for (int i = 0; i < 40; i++) pos += snprintf(deep + pos, sizeof deep - (size_t)pos, "(1 + ");
    pos += snprintf(deep + pos, sizeof deep - (size_t)pos, "1");
    for (int i = 0; i < 40; i++) pos += snprintf(deep + pos, sizeof deep - (size_t)pos, ")");
    for (int i = 0; i < 120; i++) pos += snprintf(deep + pos, sizeof deep - (size_t)pos, " + 1");
    snprintf(deep + pos, sizeof deep - (size_t)pos,
             ";\n  int s = 0;\n"
             "  for (int i = 0; i < 2; i++)\n"
             "    for (int j = 0; j < 2; j++)\n"
             "      for (int k = 0; k < 2; k++) s += x;\n"
             "  printf(\"%%d\\n\", s);\n  return 0;\n}\n");
    VmResult r;
    vm_run(deep, &r);
    CHECK(r.ok);
    VmFacts f;
    vm_facts(0, &f);
    CHECK(f.nested_loops && !f.recursive && f.loops == 3 && f.prints_variable);

    /* 2. 10-function mutual recursion cycle (f0 -> f1 -> ... -> f9 -> f0) */
    const char *mutual =
        "#include <stdio.h>\n"
        "int f0(int n); int f1(int n); int f2(int n); int f3(int n); int f4(int n);\n"
        "int f5(int n); int f6(int n); int f7(int n); int f8(int n); int f9(int n);\n"
        "int f0(int n) { return n <= 0 ? 0 : f1(n - 1); }\n"
        "int f1(int n) { return n <= 0 ? 1 : f2(n - 1); }\n"
        "int f2(int n) { return n <= 0 ? 2 : f3(n - 1); }\n"
        "int f3(int n) { return n <= 0 ? 3 : f4(n - 1); }\n"
        "int f4(int n) { return n <= 0 ? 4 : f5(n - 1); }\n"
        "int f5(int n) { return n <= 0 ? 5 : f6(n - 1); }\n"
        "int f6(int n) { return n <= 0 ? 6 : f7(n - 1); }\n"
        "int f7(int n) { return n <= 0 ? 7 : f8(n - 1); }\n"
        "int f8(int n) { return n <= 0 ? 8 : f9(n - 1); }\n"
        "int f9(int n) { return n <= 0 ? 9 : f0(n - 1); }\n"
        "int main(void) { int v = f0(12); printf(\"%d\\n\", v); return 0; }\n";
    vm_run(mutual, &r);
    CHECK(r.ok && strcmp(r.output, "2\n") == 0);
    vm_facts(0, &f);
    CHECK(f.recursive && !f.nested_loops && f.functions == 11);
}
