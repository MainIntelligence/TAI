#pragma once
//Included at the end of Tree.h: needs TypeTree and the global tree

/******************** CORE CONCEPTS ***********************/
/* The concepts the code reasons with by name (being, behavior, saying, the branches: action, noun, ...) are
   constants: CORE(being) is the being concept's node, W(CORE(being)) its word in a meaning (World::W). They're
   resolved once from their keys (Tree.h LANGUAGES: a concept's name sense; P:parent picks among concepts sharing a
   key) whenever the dictionary is another load than the one they were resolved from (TypeTree::gen: copies keep it,
   an import or a load gets a new one), so the code never looks a concept up by a language's word, and a key is
   spelled in one place: this table. 0 if the dictionary has no such concept (Missing lists them).
   PROBLEM: tags (PAST, PLURAL), pronoun and grammar-word checks by spelling (they, us, that) are still strings */
#define CORE_CONCEPTS(X) \
  X(computer_language, "computer language", "") \
  X(mechanism, "language mechanism", "") \
  X(purpose, "purpose", "") \
  X(exception, "exception", "") \
  X(computing, "computing", "") \
  X(statement_ending, "statement ending", "") \
  X(block_marking, "block marking", "") \
  X(newline, "newline", "") \
  X(indentation, "indentation", "") \
  X(tag, "tag", "") \
  X(typing, "typing", "") \
  X(dynamic_typing, "dynamic typing", "") \
  X(needing, "needing", "") \
  X(style_language, "style language", "") \
  X(online, "online", "adjective") X(offline, "offline", "adjective") X(pronouncing, "pronouncing", "action") \
  X(changing_a_mind, "changing-a-mind", "") \
  X(valid, "valid", "") \
  X(really, "really", "") X(making_up, "making up", "") X(true_, "true", "") \
  X(a, "a", "") \
  X(about, "about", "") \
  X(acting, "acting", "") \
  X(action, "action", "") \
  X(adjective, "adjective", "") \
  X(adjectiveword, "adjectiveword", "") \
  X(adverb, "adverb", "") \
  X(after, "after", "") \
  X(agreeing, "agreeing", "") \
  X(taking, "taking", "") \
  X(almost_all, "almost all", "") \
  X(and_, "and", "") \
  X(animal, "animal", "") \
  X(article, "article", "") \
  X(asking, "asking", "") \
  X(aspect, "aspect", "") \
  X(at, "at", "") \
  X(away, "away", "") \
  X(bat_tool, "bat", "P:tool") \
  X(when, "when", "") \
  X(living, "living", "") \
  X(body_part, "body part", "") \
  X(part, "part", "") X(working, "working", "") X(without, "without", "") X(food, "food", "") \
  X(nobody, "nobody", "") \
  X(creature, "creature", "") \
  X(believing, "believing", "") \
  X(laughing, "laughing", "") \
  X(letting, "letting", "") \
  X(missing, "missing", "") \
  X(loving, "loving", "") \
  X(finding, "finding", "") \
  X(beauty, "beauty", "") \
  X(in_order_to, "in order to", "") \
  X(because, "because", "") \
  X(before, "before", "") \
  X(behavior, "behavior", "") \
  X(being, "being", "") \
  X(but, "but", "") X(definitely, "definitely", "") X(all_, "all", "") X(most, "most", "") \
  X(by_near, "by", "P:near") \
  X(calling, "calling", "") \
  X(naming, "naming", "") \
  X(can, "can", "") \
  X(coming, "coming", "") \
  X(concept_, "concept", "") \
  X(conjunction, "conjunction", "") \
  X(could, "could", "") \
  X(detail, "detail", "") \
  X(ending, "ending", "") \
  X(first, "first", "") \
  X(grammar_question, "?", "P:grammar") \
  X(determiner, "determiner", "") \
  X(difference, "difference", "") \
  X(dog, "dog", "") \
  X(doing, "doing", "") \
  X(eating, "eating", "") \
  X(existing, "existing", "") \
  X(expecting, "expecting", "") \
  X(few, "few", "") \
  X(for_, "for", "") \
  X(from, "from", "") \
  X(getting, "getting", "") \
  X(goodness, "goodness", "") X(sad, "sad", "") X(afraid, "afraid", "") X(funny, "funny", "") X(still, "still", "") X(again, "again", "") X(up_particle, "up", "P:adverb") X(secret, "secret", "") X(losing, "losing", "") X(reason, "reason", "") X(good, "good", "") \
  X(great_magnitude, "great", "P:magnitude") \
  X(happening, "happening", "") \
  X(having, "having", "") \
  X(how, "how", "") \
  X(winning, "winning", "") \
  X(stopping, "stopping", "") \
  X(giving, "giving", "") \
  X(helping, "helping", "") \
  X(mattering, "mattering", "") X(sometimes, "sometimes", "") X(caring, "caring", "") X(gently, "gently", "") X(truth, "truth", "") X(kind_kindness, "kind", "P:kindness") X(a_value, "value", "") X(important, "important", "") X(most_, "most_", "") \
  X(hurting, "hurting", "") \
  X(if_, "if", "") \
  X(if_and_only_if, "if and only if", "") \
  X(in, "in", "") \
  X(interjection, "interjection", "") \
  X(it, "it", "") \
  X(kind, "kind", "P:thing") X(remaining, "remaining", "") X(gone, "gone", "") X(parent, "parent", "") X(promise, "promise", "") X(keeping, "keeping", "") X(breaking, "breaking", "") X(her, "her", "") X(his, "his", "") X(i, "I", "") X(this_, "this", "") X(that, "that", "") X(promising, "promising", "") X(whom, "whom", "") X(showing, "showing", "") X(forgetting, "forgetting", "") X(blaming, "blaming", "") X(trusting, "trusting", "") X(wrong, "wrong", "") X(old_, "old", "") X(well, "well", "") X(friend_, "friend", "") X(liking, "liking", "") X(hating, "hating", "") X(bad, "bad", "") \
  X(kind_adjective, "kind", "P:adjective") \
  X(knowing, "knowing", "") \
  X(language, "language", "") \
  X(last, "last", "") \
  X(nounword, "nounword", "") \
  X(adverbword, "adverbword", "") \
  X(pronounword, "pronounword", "") \
  X(conjunctionword, "conjunctionword", "") \
  X(opposite, "opposite", "") \
  X(synonym, "synonym", "") \
  X(letter, "letter", "") \
  X(spelling, "spelling", "") \
  X(rhyming, "rhyming", "") \
  X(object, "object", "") \
  X(past, "past", "") \
  X(plural, "plural", "") \
  X(future_adjective, "future", "P:shifted") \
  X(gender, "gender", "P:grammatical") \
  X(futureword, "futureword", "") \
  X(infinitive, "infinitive", "P:word") \
  X(caseword, "caseword", "") \
  X(nominativeword, "nominativeword", "") \
  X(accusativeword, "accusativeword", "") \
  X(prepositionword, "prepositionword", "") \
  X(present, "present", "") \
  X(question, "question", "") \
  X(seeing, "seeing", "P:action") \
  X(knowledge, "knowledge", "") \
  X(like_preposition, "like", "P:preposition") \
  X(such_as, "such as", "P:preposition") \
  X(similar, "similar", "P:likeness") \
  X(looking, "looking", "") \
  X(lying, "lying", "") \
  X(honest, "honest", "") X(happy, "happy", "") X(angry, "angry", "") \
  X(magnitude, "magnitude", "") \
  X(making, "making", "") \
  X(substance, "substance", "") \
  X(material, "material", "") X(liquid, "liquid", "") \
  X(holding, "holding", "") \
  X(containing, "containing", "") X(ownership, "ownership", "") X(contents, "contents", "") X(theme, "theme", "") X(full, "full", "") \
  X(both, "both", "") \
  X(building_, "building", "action") \
  X(me, "me", "") \
  X(meaning, "meaning", "") \
  X(minus_operator, "minus", "P:operator") \
  X(moving, "moving", "") \
  X(my, "my", "") \
  X(no_determiner, "no", "P:determiner") \
  X(no_interjection, "no", "P:interjection") \
  X(not_, "not", "") \
  X(noun, "noun", "") \
  X(number_thing, "number", "P:thing") \
  X(of, "of", "") \
  X(operator_, "operator", "") \
  X(or_, "or", "") \
  X(people, "people", "") \
  X(mind, "mind", "") \
  X(into, "into", "") \
  X(person, "person", "") \
  X(personality, "personality", "") \
  X(place, "place", "") \
  X(event, "event", "") \
  X(twice, "twice", "") \
  X(physical_thing, "physical thing", "") X(universe, "universe", "") X(physical_object, "physical object", "") \
  X(plus, "plus", "") \
  X(possibly, "possibly", "") \
  X(preposition, "preposition", "") \
  X(mood, "mood", "") \
  X(time_thing, "time", "P:thing") \
  X(in_place, "in", "P:preposition") \
  X(on_place, "on", "P:preposition") \
  X(probably, "probably", "") \
  X(pronoun, "pronoun", "") \
  X(property, "property", "") \
  X(proving, "proving", "") \
  X(quality, "quality", "") \
  X(relative, "relative", "") \
  X(remembering, "remembering", "") \
  X(rule, "rule", "") \
  X(running, "running", "") \
  X(saying, "saying", "") \
  X(learning, "learning", "") \
  X(reading, "reading", "") \
  X(hearing, "hearing", "") \
  X(feeling, "feeling", "") X(tasting, "tasting", "") X(touching, "touching", "") X(pain, "pain", "") X(body, "body", "") X(depending, "depending", "") X(injury, "injury", "") X(through, "through", "") X(falling, "falling", "") \
  X(scaled, "scaled", "") \
  X(should, "should", "") \
  X(singular, "singular", "") \
  X(some, "some", "") X(many, "many", "") \
  X(someone, "someone", "") \
  X(something, "something", "") \
  X(starting, "starting", "") X(opening, "opening", "") X(fictional, "fictional", "") \
  X(step, "step", "") \
  X(story, "story", "") \
  X(subject, "subject", "") \
  X(sum, "sum", "") \
  X(telling, "telling", "") \
  X(than, "than", "") X(equalling, "equalling", "preposition") \
  X(thanking, "thanking", "") \
  X(that_something, "that", "P:something") \
  X(the, "the", "") \
  X(any_, "any", "P:determiner") X(other, "other", "P:determiner") X(same, "same", "") X(except_, "except", "") X(here, "here", "") \
  X(then, "then", "") \
  X(there, "there", "") \
  X(thing, "thing", "") \
  X(thinking, "thinking", "") \
  X(times, "times", "") \
  X(to_preposition, "to", "P:preposition") \
  X(us, "us", "") \
  X(verb, "verb", "") \
  X(very, "very", "") \
  X(with, "with", "") \
  X(wanting, "wanting", "") \
  X(what, "what", "") \
  X(which, "which", "") \
  X(whose, "whose", "") \
  X(how_many, "how many", "") X(how_much, "how much", "") \
  X(how_long, "how long", "") X(long_, "long", "") X(lasting, "lasting", "") \
  X(going, "going", "") X(leaving, "leaving", "") \
  X(where, "where", "") \
  X(who, "who", "") \
  X(why, "why", "") \
  X(while_, "while", "P:conjunction") \
  X(word, "word", "") \
  X(work, "work", "") \
  X(would, "would", "") \
  X(must, "must", "") \
  X(necessary, "necessary", "") \
  X(yes, "yes", "") \
  X(sounding, "sounding", "") \
  X(sending, "sending", "") \
  X(writing, "writing", "") \
  X(teaching, "teaching", "") \
  X(length, "length", "") \
  X(may, "may", "") \
  X(moral, "moral", "") \
  X(anyone, "anyone", "") \
  X(everyone, "everyone", "") \
  X(you, "you", "") \
  X(your, "your", "") \
  /*FLAVOR (Flavor.h): how a meaning was said, beside what it says*/ \
  X(flavor, "flavor", "") \
  X(pragmatic, "pragmatic", "P:flavor") \
  X(form_flavor, "form", "P:flavor") \
  X(topic_flavor, "topic", "P:pragmatic") \
  X(focus_flavor, "focus", "P:pragmatic") \
  X(contrast_flavor, "contrast", "P:pragmatic") \
  X(emphasis_flavor, "emphasis", "P:pragmatic") \
  X(demoted, "demoted", "P:pragmatic") \
  X(polite, "polite", "P:pragmatic") \
  X(casual, "casual", "P:pragmatic") \
  X(formal, "formal", "P:pragmatic") \
  X(rude, "rude", "P:pragmatic") \
  X(indirect, "indirect", "P:pragmatic") \
  X(sarcastic, "sarcastic", "P:pragmatic") \
  X(own_word, "own-word", "P:form") \
  X(that_said, "that-said", "P:form") \
  X(contracted, "contracted", "P:form") \
  X(uninverted, "uninverted", "P:form") \
  X(spelled, "spelled", "P:form") \
  X(digits, "digits", "P:form") \
  X(dashed, "dashed", "P:form") \
  X(of_phrase, "of-phrase", "P:form") \
  X(early_adverb, "early-adverb", "P:form") \
  X(floated, "floated", "P:form") \
  X(piped, "piped", "P:form") \
  X(to_phrase, "to-phrase", "P:form") \
  X(early_particle, "early-particle", "P:form") \
  X(number_run, "number-run", "P:form") \
  X(joined, "joined", "P:form") \
  X(sex, "sex", "P:adjective") \
  X(male, "male", "P:sex") \
  X(female, "female", "P:sex") \
  X(as_for, "as for", "P:preposition") \
  X(pseudo_cleft, "pseudo-cleft", "P:form") \
  X(as_for_flavor, "as-for", "P:form") \
  X(him, "him", "") \
  X(her_pronoun, "her", "P:someone") \
  X(them, "them", "") \
  X(dislocated, "dislocated", "P:form") \
  X(unstressed, "unstressed", "P:form") \
  X(only, "only", "P:adverb") \
  X(even_focus, "even", "P:adverb") \
  X(too, "too", "P:adverb") \
  X(denying, "denying", "P:adjective") \
  X(also, "also", "P:adverb") \
  X(linking, "linking", "P:adverb") \
  X(worded, "worded", "P:form") \
  X(please, "please", "P:adverb") \
  X(titled, "titled", "P:person") \
  X(trailing, "trailing", "P:form") \
  X(early_address, "early-address", "P:form") \
  X(stand_in, "stand-in", "P:form") \
  X(asked, "asked", "P:indirect") \
  X(wanted, "wanted", "P:indirect") \
  X(wondered, "wondered", "P:indirect") \
  X(willing, "willing", "P:form") \
  X(pleasing, "pleasing", "P:form") \
  X(wondering, "wondering", "P:thinking") \
  X(minded, "minded", "P:indirect") \
  X(minding, "minding", "") \
  X(married, "married", "") \
  X(unmarried, "unmarried", "") \
  X(stance, "stance", "P:pragmatic") \
  X(stance_adverb, "stance adverb", "P:adverb") \
  X(mid_stance, "mid-stance", "P:form") \
  X(exclaimed, "exclaimed", "P:form") \
  X(elided, "elided", "P:form") \
  X(deferent, "deferent", "P:pragmatic") \
  X(understanding, "understanding", "") \
  X(grammatical, "grammatical", "P:grammar") \
  X(masculine, "masculine", "P:gender") \
  X(feminine, "feminine", "P:gender") \
  X(feminineword, "feminineword", "") \
  X(masculineword, "masculineword", "") \
  X(pluralword, "pluralword", "") \
  X(singularword, "singularword", "") \
  X(vowel, "vowel", "") \
  X(consonant, "consonant", "") \
  X(becoming, "becoming", "") \
  X(changing, "changing", "") \
  X(using_, "using", "") \
  X(never_, "never", "") \
  X(nominative, "nominative", "P:case") \
  X(disjunctive, "disjunctive", "P:case")

struct CoreIds {
#define CORE_FIELD(id, key, spec) uint32_t id = 0;
  CORE_CONCEPTS(CORE_FIELD)
#undef CORE_FIELD
};

struct Core : CoreIds {
  uint64_t gen = ~0ull;  //the load of the dictionary they were resolved from
  //The concept keyed key; spec P:parent picks the one under parent when the key names several
  static uint32_t Find(const TypeTree& t, const std::string& key, const std::string& spec) {
    for (int keys = 1; keys >= 0; keys--) {
      for (uint32_t s : t.SensesOf(key)) {
        uint32_t n = t.senses[s].node;
        if (keys && !t.IsKey(s)) { continue; }
        if (spec.starts_with("P:") && (!t.nodes[n].parent || Lower(t.Name(t.nodes[n].parent)) != spec.substr(2))) { continue; }
        return n;
      }
    }
    return 0;
  }
  void Resolve() {
#define CORE_SET(id, key, spec) id = Find(tree, key, spec);
    CORE_CONCEPTS(CORE_SET)
#undef CORE_SET
    gen = tree.gen.v;
  }
  const CoreIds& Get() {
    if (gen != tree.gen.v) { Resolve(); }
    return *this;
  }
  //The core concepts the dictionary doesn't have
  std::vector<std::string> Missing() {
    std::vector<std::string> out;
    Get();
#define CORE_MISS(id, key, spec) if (!id) { out.push_back(std::string(key) + (std::string(spec).empty() ? "" : " " + std::string(spec))); }
    CORE_CONCEPTS(CORE_MISS)
#undef CORE_MISS
    return out;
  }
};
inline Core coreset;  //the core concepts, resolved (CORE(id))
#define CORE(id) (::coreset.Get().id)

//Which part of speech node n is
inline bool IsNoun(uint32_t n) { return tree.BranchNode(n) == CORE(noun); }
inline bool IsAction(uint32_t n) { return tree.BranchNode(n) == CORE(action); }
inline bool IsAdjective(uint32_t n) { return tree.BranchNode(n) == CORE(adjective); }
inline bool IsAdverb(uint32_t n) { return tree.BranchNode(n) == CORE(adverb); }
inline bool IsPreposition(uint32_t n) { return tree.BranchNode(n) == CORE(preposition); }
inline bool IsDeterminer(uint32_t n) { return tree.BranchNode(n) == CORE(determiner); }
inline bool IsPronoun(uint32_t n) { return tree.BranchNode(n) == CORE(pronoun); }
inline bool IsConjunction(uint32_t n) { return tree.BranchNode(n) == CORE(conjunction); }

//A word as a term: by its sense, or a concept's name
inline uint32_t SenseWord(uint32_t s) { return MkWord(tree.senses[s].sym, s); }
inline uint32_t NodeWord(uint32_t n) { return SenseWord(tree.nodes[n].name); }
