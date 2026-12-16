//Sorts.h - the five required sorting algorithms, written by hand
//each sort is a template, so the same code sorts teams, players and matches
//a "before" rule decides the order (points, goals, jersey, day...)
//templates must be defined in the header, which is why the bodies are here
#pragma once
#include <string>
#include "Models.h"

//counts the work done by the last sort, for the comparison report
struct SortCounter {
    long comparisons;
    long moves;
};
extern SortCounter sortCounter;

//one player in the directory listing, with the team they play for
struct PlayerRow {
    std::string name;
    std::string team;
    int jersey = 0;
    int goals = 0;
};

//a rule returns true when a should be placed before b
typedef bool (*RowBefore)(const TeamRow& a, const TeamRow& b);
typedef bool (*PlayerBefore)(const PlayerRow& a, const PlayerRow& b);

//team rules
bool byPoints(const TeamRow& a, const TeamRow& b);         //league order
bool byGoalsFor(const TeamRow& a, const TeamRow& b);       //most goals first
bool byGoalsAgainst(const TeamRow& a, const TeamRow& b);   //fewest conceded first
bool byWins(const TeamRow& a, const TeamRow& b);           //most wins first
bool byName(const TeamRow& a, const TeamRow& b);           //A to Z

//player rules
bool playerByName(const PlayerRow& a, const PlayerRow& b);    //A to Z
bool playerByGoals(const PlayerRow& a, const PlayerRow& b);   //most goals first
bool playerByJersey(const Player& a, const Player& b);        //squad list, lowest number first

//match rule
bool matchByDay(const Match& a, const Match& b);   //fixture rescheduler, by day then match number

/*
Input: a: squad sorted by jersey, n: size, jersey: number to find
Output: position of the jersey in a, -1 if not found
*/
int binarySearchJersey(const Player a[], int n, int jersey);


//five sorts are below:

//every comparison and swap goes through these two helpers so they are counted
template <typename T>
bool isBefore(bool (*before)(const T&, const T&), const T& a, const T& b){
    sortCounter.comparisons++;
    return before(a, b);
}

template <typename T>
void swapItems(T& a, T& b){
    T temp = a;
    a = b;
    b = temp;
    sortCounter.moves += 3;
}

/*
Bubble sort has complexity: O(n^2) worst, O(n) if already sorted (early exit)
Input: a: array, n: size, before: ordering rule
*/
template <typename T>
void bubbleSort(T a[], int n, bool (*before)(const T&, const T&)){
    for (int i=0; i<n-1; i++){
        bool swapped = false;
        for (int j=0; j<n-1-i; j++){
            if (isBefore(before, a[j+1], a[j])){
                swapItems(a[j], a[j+1]);
                swapped = true;
            }
        }
        if (!swapped)   //no swaps means already sorted, stop early
            break;
    }
}

/*
Insertion sort has complexity: O(n^2) worst, O(n) if already sorted
Input: a: array, n: size, before: ordering rule
*/
template <typename T>
void insertionSort(T a[], int n, bool (*before)(const T&, const T&)){
    for (int i=1; i<n; i++){
        T key = a[i];
        int j=i-1;
        //shift bigger items right until key's spot is found
        while (j>=0 && isBefore(before, key, a[j])){
            a[j+1] = a[j];
            sortCounter.moves++;
            j--;
        }
        a[j+1] = key;
        sortCounter.moves++;
    }
}

/*
Selection sort has complexity: O(n^2) always, but at most n-1 swaps
Input: a: array, n: size, passes: rounds to run, before: ordering rule
Stopping after "passes" rounds leaves the best "passes" items in place,
which is all the bracket seeding needs. passes = n for a full sort
*/
template <typename T>
void selectionSort(T a[], int n, int passes, bool (*before)(const T&, const T&)){
    for (int i=0; i<passes && i<n - 1; i++){
        int best = i;
        for (int j=i+1; j<n; j++)
            if (isBefore(before, a[j], a[best]))
                best = j;
        if (best != i)
            swapItems(a[i], a[best]);
    }
}

/*
Input: a: array, lo, hi: range, before: ordering rule
Output: final position of the pivot (last item of the range)
*/
template <typename T>
int partition(T a[], int lo, int hi, bool (*before)(const T&, const T&)){
    T pivot=a[hi];
    int i=lo-1;
    for (int j=lo; j<hi; j++){
        if (isBefore(before, a[j], pivot)){
            i++;
            if (i != j)
                swapItems(a[i], a[j]);
        }
    }
    if (i+1 != hi)
        swapItems(a[i+1], a[hi]);
    return i + 1;
}

/*
Quick sort has complexity: O(n log n) average, O(n^2) worst (bad pivots)
Input: a: array, lo, hi: range to sort, before: ordering rule
*/
template <typename T>
void quickSort(T a[], int lo, int hi, bool (*before)(const T&, const T&)){
    if (lo >= hi)   //base case: 0 or 1 item
        return;
    int p = partition(a, lo, hi, before);
    quickSort(a, lo, p - 1, before);
    quickSort(a, p + 1, hi, before);
}

/*
Input: a: array, lo..mid and mid+1..hi: two sorted halves, before: ordering rule
Joins the two halves into one sorted range
*/
template <typename T>
void merge(T a[], int lo, int mid, int hi, bool (*before)(const T&, const T&)){
    T* temp = new T[hi-lo+1];   //sized to the range, so any n works
    int i=lo, j = mid+1, k=0;
    while (i<=mid && j<=hi){
        //take from the left half on ties, which keeps the sort stable
        if (isBefore(before, a[j], a[i]))
            temp[k++] = a[j++];
        else
            temp[k++] = a[i++];
    }
    while (i<=mid)
        temp[k++] = a[i++];
    while (j<=hi)
        temp[k++] = a[j++];
    for (int t=0; t<k; t++)
        a[lo+t] = temp[t];
    sortCounter.moves += 2 * k;     //copied out and back
    delete[] temp;
}

/*
Merge sort has complexity: O(n log n) always, and stable
Input: a: array, lo, hi: range to sort, before: ordering rule
*/
template <typename T>
void mergeSort(T a[], int lo, int hi, bool (*before)(const T&, const T&)){
    if (lo>=hi)   //base case: 0 or 1 item
        return;
    int mid = (lo + hi) / 2;
    mergeSort(a, lo, mid, before);
    mergeSort(a, mid + 1, hi, before);
    merge(a, lo, mid, hi, before);
}
