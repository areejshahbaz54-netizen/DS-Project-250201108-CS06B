// generate_words.cpp
// =========================================================================
// Dataset generator for WordHunt.
//
// There are only a few thousand real 5-letter English words -- far below the
// 100,000+ scale the project mandates.  So we build a large, reproducible
// dictionary of fixed-length tokens by:
//   1. seeding with real common 5-letter words, then
//   2. synthetically generating pronounceable consonant/vowel tokens
//      (CVCVC, CVCCV, ...), spread across the letter space to expose true
//      asymptotic scaling.
// The synthetic nature of the bulk data is disclosed in Section 6 of the report.
//
// Deterministic (fixed seed) -> identical dictionary every run.
//
// Usage:
//   generate_words.exe --count 120000 --out data/words_full.txt
// =========================================================================
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MKDIR(p) mkdir(p, 0755)
#endif

static const char* VOWELS = "aeiou";
static const char* CONS   = "bcdfghjklmnpqrstvwxyz";

// A compact seed of real 5-letter English words.
static const char* SEED =
"apple crane slate trace adieu audio house mouse round sound pound found about "
"above actor acute admit adopt after again agent agree ahead alarm album alert "
"alike alive allow alone along alter among anger angle angry apart apron arena "
"argue arise array aside asset avoid awake award aware badly baker basic beach "
"began begin begun being below bench birth black blame blank blast blind block "
"blood board boost booth bound brain brand bread break breed brief bring broad "
"brown build built burst buyer cabin cable candy cargo carry catch cause chain "
"chair chaos charm chart chase cheap check chest chief child china chose civil "
"claim class clean clear click climb clock close cloud coach coast could count "
"court cover craft crash cream crime cross crowd crown crude curve cycle daily "
"dance dated dealt death delay depth doing doubt dozen draft drama drawn dream "
"dress drill drink drive drove dying eager early earth eight elite empty enemy "
"enjoy enter entry equal error event every exact exist extra faith false fault "
"favor fence fewer fiber field fifth fifty fight final first fixed flame flash "
"fleet floor focus force forth forty forum frame frank fraud fresh front fruit "
"fully funny ghost giant given glass globe glory going grace grade grand grant "
"grass grave great green greet gross group grown guard guess guest guide happy "
"harsh heart heavy hence hobby horse hotel human humor ideal image index inner "
"input issue joint judge juice known label labor large laser later laugh layer "
"learn lease least leave legal lemon level light limit links lived liver local "
"logic loose lower lucky lunch lying magic major maker march match mayor meant "
"medal media metal meter might minor minus mixed model money month moral motor "
"mount mouth movie music needs nerve never newly night noble noise north noted "
"novel nurse occur ocean offer often order other ought paint panel paper party "
"peace phase phone photo piano piece pilot pitch place plain plane plant plate "
"point pound power press price pride prime print prior prize proof proud prove "
"queen quick quiet quite radio raise range rapid ratio reach ready realm rebel "
"refer relax reply right rigid rival river robot rough round route royal rural "
"scale scene scope score sense serve setup seven shall shape share sharp sheet "
"shelf shell shift shine shirt shock shoot shore short shown sides sight silly "
"since sixth sixty skill sleep slide small smart smile smoke solid solve sorry "
"sound south space spare speak speed spend spent split spoke sport staff stage "
"stake stand stare start state steam steel steep steer stick still stock stone "
"stood store storm story strip study stuff style sugar suite super sweet table "
"taken taste taxes teach teeth thank theft their theme there these thick thing "
"think third those three threw throw thumb tiger tight timer tired title today "
"token topic total touch tough tower track trade trail train treat trend trial "
"tribe trick tried troop truck truly trust truth twice twist tying ultra uncle "
"under undue union unite unity until upper upset urban usage usual valid value "
"video virus visit vital vocal voice waste watch wheel where which while white "
"whole whose woman world worry worse worst worth would wound write wrong wrote "
"yield young youth";

int main(int argc, char** argv) {
    long count = 120000;
    int  length = 5;
    unsigned seed = 20261222u;
    std::string out = "data/words_full.txt";

    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--count") && i + 1 < argc) count = std::atol(argv[++i]);
        else if (!std::strcmp(argv[i], "--length") && i + 1 < argc) length = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--seed") && i + 1 < argc) seed = (unsigned)std::atol(argv[++i]);
        else if (!std::strcmp(argv[i], "--out") && i + 1 < argc) out = argv[++i];
    }

    std::mt19937 rng(seed);
    std::set<std::string> words;

    // 1) seed real words of the right length
    std::string seedStr(SEED);
    std::string w;
    std::istringstream iss(seedStr);
    while (iss >> w) if ((int)w.size() == length) words.insert(w);

    // 2) synthetic pronounceable tokens
    static const char* patterns[] =
        {"cvcvc", "cvccv", "cvcvv", "vcvcv", "ccvcv", "cvvcv", "cvccc"};
    std::uniform_int_distribution<int> pPat(0, 6);
    std::uniform_int_distribution<int> pV(0, 4);
    std::uniform_int_distribution<int> pC(0, 20);

    while ((long)words.size() < count) {
        std::string pat = patterns[pPat(rng)];
        std::string token(length, 'a');
        for (int k = 0; k < length; ++k) {
            char p = (k < (int)pat.size()) ? pat[k] : 'c';
            token[k] = (p == 'v') ? VOWELS[pV(rng)] : CONS[pC(rng)];
        }
        words.insert(token);
    }

    // shuffle so the file is not in sorted order
    std::vector<std::string> all(words.begin(), words.end());
    std::shuffle(all.begin(), all.end(), rng);

    // make sure the output directory exists (best-effort)
    std::string dir;
    size_t slash = out.find_last_of("/\\");
    if (slash != std::string::npos) { dir = out.substr(0, slash); MKDIR(dir.c_str()); }

    std::ofstream f(out.c_str());
    for (size_t i = 0; i < all.size(); ++i) {
        f << all[i];
        if (i + 1 < all.size()) f << '\n';
    }
    f.close();
    std::cout << "Wrote " << all.size() << " unique " << length
              << "-letter words -> " << out << "\n";

    // small committed sample
    std::string samplePath = dir.empty() ? "sample_words.txt" : dir + "/sample_words.txt";
    std::ofstream s(samplePath.c_str());
    for (size_t i = 0; i < all.size() && i < 5000; ++i) {
        s << all[i];
        if (i + 1 < all.size() && i + 1 < 5000) s << '\n';
    }
    s.close();
    std::cout << "Wrote " << (all.size() < 5000 ? all.size() : 5000)
              << "-word sample -> " << samplePath << "\n";
    return 0;
}
