
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 스택 크기 설정 (AVL 트리 재귀 깊이 대비)
#pragma comment(linker, "/STACK:64000000")

#define MAX_NAME_LEN 50
#define MAX_LINE_LEN 200

// ============================================================================
//   데이터 구조체 및 전역 변수
// ============================================================================
typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    char gender;
    int korean;
    int english;
    int math;
    int total_grade;
} Student;

long long comp_count = 0; // 비교 횟수 측정용

// ============================================================================
//   데이터 로드 함수
// ============================================================================
Student* load_students(const char* filename, int* out_count) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        printf("[오류] 파일 '%s'을 찾을 수 없습니다.\n", filename);
        return NULL;
    }

    int capacity = 100000; // 충분히 큰 크기로 잡음
    Student* arr = (Student*)malloc(sizeof(Student) * capacity);
    int count = 0;
    char line[MAX_LINE_LEN];

    fgets(line, sizeof(line), fp); // 헤더 스킵

    while (fgets(line, sizeof(line), fp)) {
        Student s;
        char* token = strtok(line, ","); s.id = atoi(token);
        token = strtok(NULL, ","); strncpy(s.name, token, MAX_NAME_LEN);
        token = strtok(NULL, ","); s.gender = token[0];
        token = strtok(NULL, ","); s.korean = atoi(token);
        token = strtok(NULL, ","); s.english = atoi(token);
        token = strtok(NULL, ","); s.math = atoi(token);
        s.total_grade = s.korean + s.english + s.math;
        arr[count++] = s;
    }
    fclose(fp);
    *out_count = count;
    return arr;
}

// ============================================================================
//   1. 비정렬 배열 (Unsorted Array)
//   - 검색: 순차 탐색 (Sequential Search)
//   - 삽입: 맨 뒤에 추가
//   - 삭제: 찾아서 당기기 (Shift)
// ============================================================================
int unsorted_search(Student* arr, int n, int target_id) {
    for (int i = 0; i < n; i++) {
        comp_count++;
        if (arr[i].id == target_id) return i;
    }
    return -1;
}

void unsorted_insert(Student* arr, int* n, Student data) {
    // 비정렬이므로 맨 뒤에 넣고 끝 (비교 없음)
    // *단, 중복 체크를 한다면 비교가 발생하겠지만, 여기선 순수 삽입 비용만 측정
    arr[*n] = data;
    (*n)++;
}

void unsorted_delete(Student* arr, int* n, int target_id) {
    int idx = unsorted_search(arr, *n, target_id); // 검색 비용 포함
    if (idx != -1) {
        // 찾은 위치부터 끝까지 당김 (Shift)
        for (int i = idx; i < *n - 1; i++) {
            arr[i] = arr[i + 1];
        }
        (*n)--;
    }
}

// ============================================================================
//   2. 정렬된 배열 (Sorted Array)
//   - 검색: 이진 탐색 (Binary Search)
//   - 삽입: 위치 찾고 당겨서 넣기
//   - 삭제: 위치 찾고 당겨서 지우기
// ============================================================================
int sorted_search(Student* arr, int n, int target_id) {
    int left = 0, right = n - 1;
    while (left <= right) {
        int mid = left + (right - left) / 2;
        comp_count++;
        if (arr[mid].id == target_id) return mid;

        comp_count++;
        if (arr[mid].id < target_id) left = mid + 1;
        else right = mid - 1;
    }
    return -1;
}

void sorted_insert(Student* arr, int* n, Student data) {
    // 들어갈 위치 찾기 (이진 탐색 응용)
    int i = *n - 1;
    while (i >= 0) {
        comp_count++;
        if (arr[i].id > data.id) {
            arr[i + 1] = arr[i]; // 뒤로 밀기
            i--;
        }
        else {
            break;
        }
    }
    arr[i + 1] = data;
    (*n)++;
}

void sorted_delete(Student* arr, int* n, int target_id) {
    int idx = sorted_search(arr, *n, target_id); // 이진 탐색으로 위치 찾기
    if (idx != -1) {
        // 찾은 위치 뒤의 것들을 앞으로 당김
        for (int i = idx; i < *n - 1; i++) {
            arr[i] = arr[i + 1];
        }
        (*n)--;
    }
}

// ============================================================================
//   3. AVL 트리 (AVL Tree)
//   - 검색/삽입/삭제 모두 O(log n) 유지
// ============================================================================
typedef struct AVLNode {
    Student data;
    struct AVLNode* left;
    struct AVLNode* right;
    int height;
} AVLNode;

int get_height(AVLNode* n) { return (n == NULL) ? 0 : n->height; }
int get_max(int a, int b) { return (a > b) ? a : b; }

AVLNode* new_node(Student data) {
    AVLNode* node = (AVLNode*)malloc(sizeof(AVLNode));
    node->data = data;
    node->left = node->right = NULL;
    node->height = 1;
    return node;
}

AVLNode* right_rotate(AVLNode* y) {
    AVLNode* x = y->left;
    AVLNode* T2 = x->right;
    x->right = y; y->left = T2;
    y->height = get_max(get_height(y->left), get_height(y->right)) + 1;
    x->height = get_max(get_height(x->left), get_height(x->right)) + 1;
    return x;
}

AVLNode* left_rotate(AVLNode* x) {
    AVLNode* y = x->right;
    AVLNode* T2 = y->left;
    y->left = x; x->right = T2;
    x->height = get_max(get_height(x->left), get_height(x->right)) + 1;
    y->height = get_max(get_height(y->left), get_height(y->right)) + 1;
    return y;
}

int get_balance(AVLNode* n) { return (n == NULL) ? 0 : get_height(n->left) - get_height(n->right); }

AVLNode* insert_avl(AVLNode* node, Student data) {
    if (node == NULL) return new_node(data);

    comp_count++;
    if (data.id < node->data.id) node->left = insert_avl(node->left, data);
    else if (data.id > node->data.id) node->right = insert_avl(node->right, data);
    else return node; // 중복 ID 허용 안 함

    node->height = 1 + get_max(get_height(node->left), get_height(node->right));
    int balance = get_balance(node);

    // LL Case
    if (balance > 1 && data.id < node->left->data.id) { comp_count++; return right_rotate(node); }
    // RR Case
    if (balance < -1 && data.id > node->right->data.id) { comp_count++; return left_rotate(node); }
    // LR Case
    if (balance > 1 && data.id > node->left->data.id) {
        comp_count++; node->left = left_rotate(node->left); return right_rotate(node);
    }
    // RL Case
    if (balance < -1 && data.id < node->right->data.id) {
        comp_count++; node->right = right_rotate(node->right); return left_rotate(node);
    }
    return node;
}

AVLNode* search_avl(AVLNode* root, int id) {
    if (root == NULL) return NULL;
    comp_count++;
    if (id == root->data.id) return root;

    comp_count++;
    if (id < root->data.id) return search_avl(root->left, id);
    return search_avl(root->right, id);
}

AVLNode* min_value_node(AVLNode* node) {
    AVLNode* current = node;
    while (current->left != NULL) current = current->left;
    return current;
}

AVLNode* delete_avl(AVLNode* root, int id) {
    if (root == NULL) return root;

    comp_count++;
    if (id < root->data.id) root->left = delete_avl(root->left, id);
    else if (id > root->data.id) { comp_count++; root->right = delete_avl(root->right, id); }
    else { // 찾음 (삭제 수행)
        if ((root->left == NULL) || (root->right == NULL)) {
            AVLNode* temp = root->left ? root->left : root->right;
            if (temp == NULL) { temp = root; root = NULL; }
            else *root = *temp;
            free(temp);
        }
        else {
            AVLNode* temp = min_value_node(root->right);
            root->data = temp->data;
            root->right = delete_avl(root->right, temp->data.id);
        }
    }

    if (root == NULL) return root;

    root->height = 1 + get_max(get_height(root->left), get_height(root->right));
    int balance = get_balance(root);

    if (balance > 1 && get_balance(root->left) >= 0) return right_rotate(root);
    if (balance > 1 && get_balance(root->left) < 0) { root->left = left_rotate(root->left); return right_rotate(root); }
    if (balance < -1 && get_balance(root->right) <= 0) return left_rotate(root);
    if (balance < -1 && get_balance(root->right) > 0) { root->right = right_rotate(root->right); return left_rotate(root); }

    return root;
}

void free_avl(AVLNode* node) {
    if (node) { free_avl(node->left); free_avl(node->right); free(node); }
}

// ============================================================================
//   메인 함수
// ============================================================================
int main(void) {
    int cnt;
    Student* data = load_students("dataset_id_ascending.csv", &cnt);
    if (!data) return 1;

    printf("=== 과제 11: 자료구조별 성능 비교 (데이터: %d개) ===\n\n", cnt);

    // 1. 데이터 구조 준비
    // (1) 비정렬 배열: 데이터 그대로 복사
    Student* arr_unsorted = (Student*)malloc(sizeof(Student) * (cnt + 100)); // 여유 공간
    memcpy(arr_unsorted, data, sizeof(Student) * cnt);
    int cnt_unsorted = cnt;

    // (2) 정렬된 배열: 이미 파일이 정렬되어 있으므로 그대로 복사 (아니면 퀵소트 필요)
    Student* arr_sorted = (Student*)malloc(sizeof(Student) * (cnt + 100));
    memcpy(arr_sorted, data, sizeof(Student) * cnt);
    int cnt_sorted = cnt;

    // (3) AVL 트리: 데이터 삽입하여 트리 구성
    AVLNode* avl_root = NULL;
    for (int i = 0; i < cnt; i++) {
        // 트리 구성 비용은 측정에서 제외 (초기화 과정)
        avl_root = insert_avl(avl_root, data[i]);
    }

    // 2. 테스트 데이터 설정
    int search_target_id = data[cnt / 2].id; // 중간에 있는 ID 검색
    Student new_student = { 999999, "TestUser", 'M', 100, 100, 100, 300 }; // 없는 ID

    printf("%-20s | %-15s | %-15s | %-15s\n", "자료구조", "검색(Search)", "삽입(Insert)", "삭제(Delete)");
    printf("----------------------------------------------------------------------------\n");

    // --- [1] 비정렬 배열 테스트 ---
    printf("%-20s | ", "비정렬 배열");

    // 검색
    comp_count = 0;
    unsorted_search(arr_unsorted, cnt_unsorted, search_target_id);
    printf("%-10lld회   | ", comp_count);

    // 삽입
    comp_count = 0;
    unsorted_insert(arr_unsorted, &cnt_unsorted, new_student);
    printf("%-10lld회   | ", comp_count);

    // 삭제
    comp_count = 0;
    unsorted_delete(arr_unsorted, &cnt_unsorted, new_student.id);
    printf("%-10lld회\n", comp_count);


    // --- [2] 정렬된 배열 테스트 ---
    printf("%-20s | ", "정렬된 배열");

    // 검색 (Binary Search)
    comp_count = 0;
    sorted_search(arr_sorted, cnt_sorted, search_target_id);
    printf("%-10lld회   | ", comp_count);

    // 삽입 (위치 찾아서 밀기)
    comp_count = 0;
    sorted_insert(arr_sorted, &cnt_sorted, new_student);
    printf("%-10lld회   | ", comp_count);

    // 삭제 (위치 찾아서 당기기)
    comp_count = 0;
    sorted_delete(arr_sorted, &cnt_sorted, new_student.id);
    printf("%-10lld회\n", comp_count);


    // --- [3] AVL 트리 테스트 ---
    printf("%-20s | ", "AVL 트리");

    // 검색
    comp_count = 0;
    search_avl(avl_root, search_target_id);
    printf("%-10lld회   | ", comp_count);

    // 삽입
    comp_count = 0;
    avl_root = insert_avl(avl_root, new_student);
    printf("%-10lld회   | ", comp_count);

    // 삭제
    comp_count = 0;
    avl_root = delete_avl(avl_root, new_student.id);
    printf("%-10lld회\n", comp_count);

    // 메모리 해제
    free(data);
    free(arr_unsorted);
    free(arr_sorted);
    free_avl(avl_root);

    return 0;
}