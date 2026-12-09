int global_x = 10;

int add(int a, int b) {
    return a + b;
}

int main() {
    int arr[4];
    int init_arr[3] = {10, 20};
    int i = 0;

    arr[0] = 5;
    arr[i + 1] = init_arr[0] + arr[0] * 2;

    while (i < 3) {
        i++;
        global_x += arr[0];
    }

    if (arr[1] == 20) {
        init_arr[2] = 99;
    } else if (arr[1] > 20) {
        init_arr[2] = 1;
    } else {
        init_arr[2] = 0;
    }

    return 0;
}