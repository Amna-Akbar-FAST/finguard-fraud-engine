#include <iostream>
#include <vector>
#include <string>
#include <random>
using namespace std;

struct StringSet
{
    vector<vector<string>> buckets;
    int count;

    StringSet(int numBuckets = 10007) : buckets(numBuckets), count(0)
    {
    }

    size_t getHash(const string& s) const
    {
        size_t h = 5381;
        for (char c : s)
        {
            h = ((h << 5) + h) + (unsigned char)c;
        }
        return h % buckets.size();
    }

    bool contains(const string& s) const
    {
        size_t idx = getHash(s);
        for (const string& item : buckets[idx])
        {
            if (item == s)
            {
                return true;
            }
        }
        return false;
    }

    bool insert(const string& s)
    {
        size_t idx = getHash(s);
        for (const string& item : buckets[idx])
        {
            if (item == s)
            {
                return false;
            }
        }
        buckets[idx].push_back(s);
        count++;
        return true;
    }

    bool erase(const string& s)
    {
        size_t idx = getHash(s);
        for (size_t i = 0; i < buckets[idx].size(); ++i)
        {
            if (buckets[idx][i] == s)
            {
                buckets[idx][i] = buckets[idx].back();
                buckets[idx].pop_back();
                count--;
                return true;
            }
        }
        return false;
    }

    int size() const
    {
        return count;
    }

    bool empty() const
    {
        return count == 0;
    }

    vector<string> toVector() const
    {
        vector<string> res;
        for (const auto& bucket : buckets)
        {
            for (const string& s : bucket)
            {
                res.push_back(s);
            }
        }
        return res;
    }
};

// Custom FIFO Queue for BFS (replaces std::queue)
struct BFSQueue
{
    vector<string> words;
    vector<int> steps;
    int head = 0;

    void push(const string& w, int s)
    {
        words.push_back(w);
        steps.push_back(s);
    }

    bool empty() const
    {
        return head >= (int)words.size();
    }

    string frontWord() const
    {
        return words[head];
    }

    int frontStep() const
    {
        return steps[head];
    }

    void pop()
    {
        head++;
    }
};

// 1. Plain BFS
int ladderLengthPlainBFS(string beginWord, string endWord, vector<string>& wordList, int& poppedCount)
{
    poppedCount = 0;
    StringSet dict;
    for (const string& w : wordList)
    {
        dict.insert(w);
    }

    if (!dict.contains(endWord))
    {
        return 0;
    }

    BFSQueue q;
    q.push(beginWord, 1);
    dict.erase(beginWord);

    while (!q.empty())
    {
        string word = q.frontWord();
        int steps = q.frontStep();
        q.pop();
        poppedCount++;

        if (word == endWord)
        {
            return steps;
        }

        for (int i = 0; i < (int)word.size(); ++i)
        {
            char orig = word[i];
            for (char c = 'a'; c <= 'z'; ++c)
            {
                if (c == orig)
                {
                    continue;
                }
                word[i] = c;
                if (dict.contains(word))
                {
                    dict.erase(word);
                    q.push(word, steps + 1);
                }
            }
            word[i] = orig;
        }
    }
    return 0;
}

// 2. Bidirectional BFS (expands smaller frontier at each step)
int ladderLengthBiBFS(string beginWord, string endWord, vector<string>& wordList, int& poppedCount)
{
    poppedCount = 0;
    StringSet dict;
    for (const string& w : wordList)
    {
        dict.insert(w);
    }

    if (!dict.contains(endWord))
    {
        return 0;
    }

    StringSet beginSet(1009);
    StringSet endSet(1009);
    beginSet.insert(beginWord);
    endSet.insert(endWord);
    dict.erase(beginWord);
    dict.erase(endWord);

    int steps = 1;

    while (!beginSet.empty() && !endSet.empty())
    {
        if (beginSet.size() > endSet.size())
        {
            swap(beginSet, endSet);
        }

        StringSet nextSet(1009);
        vector<string> frontier = beginSet.toVector();

        for (string word : frontier)
        {
            poppedCount++;

            for (int i = 0; i < (int)word.size(); ++i)
            {
                char orig = word[i];
                for (char c = 'a'; c <= 'z'; ++c)
                {
                    if (c == orig)
                    {
                        continue;
                    }
                    word[i] = c;

                    if (endSet.contains(word))
                    {
                        return steps + 1;
                    }
                    if (dict.contains(word))
                    {
                        dict.erase(word);
                        nextSet.insert(word);
                    }
                }
                word[i] = orig;
            }
        }
        beginSet = move(nextSet);
        steps++;
    }
    return 0;
}

// Generates a dictionary of >= 5000 words with a guaranteed path of given length
vector<string> generateLargeTestCase(int totalWords, int wordLen, int pathLen,
    string& beginWord, string& endWord, int seed)
{
    mt19937 rng(seed);
    StringSet words(10007);

    beginWord = string(wordLen, 'a');
    string curr = beginWord;

    for (int step = 1; step < pathLen; ++step)
    {
        int pos = step % wordLen;
        curr[pos] = (char)('a' + ((curr[pos] - 'a' + 1) % 26));
        words.insert(curr);
    }
    endWord = curr;

    while (words.size() < totalWords)
    {
        string w(wordLen, 'a');
        for (int i = 0; i < wordLen; ++i)
        {
            w[i] = (char)('a' + (rng() % 26));
        }
        if (w != beginWord)
        {
            words.insert(w);
        }
    }

    return words.toVector();
}

int main()
{
    vector<string> ex1 = { "cord", "card", "ward", "warm", "word", "worm" };
    int p1 = 0, p2 = 0;
    cout << "Example 1 -> Plain BFS: " << ladderLengthPlainBFS("cold", "warm", ex1, p1)
        << "  Bi-BFS: " << ladderLengthBiBFS("cold", "warm", ex1, p2) << "\n\n";

    cout << "Large Input Benchmarks (5000+ words):\n";
    int pathLengths[5] = { 6, 8, 10, 12, 14 };
    for (int t = 0; t < 5; ++t)
    {
        string bWord, eWord;
        vector<string> dict = generateLargeTestCase(5500, 5, pathLengths[t], bWord, eWord, 100 + t);

        int plainPops = 0, biPops = 0;
        int len1 = ladderLengthPlainBFS(bWord, eWord, dict, plainPops);
        int len2 = ladderLengthBiBFS(bWord, eWord, dict, biPops);

        cout << "Test " << (t + 1) << " (Shortest Len = " << len1 << " == " << len2 << "):"
            << "Plain BFS pops = " << plainPops
            << "  Bidirectional BFS pops = " << biPops << "\n";
    }
}