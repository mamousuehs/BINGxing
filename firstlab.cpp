#include <iostream>
#include <vector>
#include <chrono>
#include <numeric>
#include <windows.h>
using namespace std;
using namespace std::chrono;

// ==========================================
// 实验 I：矩阵的每一列与向量的内积
// ==========================================

// I.a 逐列访问元素的平凡算法 (Cache 不友好)
void matrixColumnDotProductTrivial(const vector<int>& mat, const vector<int>& vec, vector<int>& res, int n) {
    fill(res.begin(), res.end(), 0);
    // 外层列，内层行 -> 内存跳跃访问
    for (int j = 0; j < n; ++j) {
        for (int i = 0; i < n; ++i) {
            res[j] += mat[i * n + j] * vec[i];
        }
    }
}

// I.b Cache 优化算法 (Cache 友好)
void matrixColumnDotProductOptimized(const vector<int>& mat, const vector<int>& vec, vector<int>& res, int n) {
    fill(res.begin(), res.end(), 0);
    // 外层行，内层列 -> 内存顺序访问
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            res[j] += mat[i * n + j] * vec[i];
        }
    }
}

// ==========================================
// 实验 II：计算 n 个数的和
// ==========================================

// II.a 逐个累加的平凡算法 (链式依赖)
long long arraySumTrivial(const vector<int>& arr, int n) {
    long long sum = 0;
    for (int i = 0; i < n; ++i) {
        sum += arr[i]; // 存在数据依赖，无法利用指令级并行
    }
    return sum;
}

// II.b 超标量优化算法 (多路累加，利用指令级并行 ILP)
long long arraySumILP(const vector<int>& arr, int n) {
    long long sum0 = 0, sum1 = 0, sum2 = 0, sum3 = 0;
    int i = 0;
    // 4路循环展开，打破依赖链
    for (; i <= n - 4; i += 4) {
        sum0 += arr[i];
        sum1 += arr[i + 1];
        sum2 += arr[i + 2];
        sum3 += arr[i + 3];
    }
    long long sum = sum0 + sum1 + sum2 + sum3;
    // 处理剩余的元素
    for (; i < n; ++i) {
        sum += arr[i];
    }

    
    return sum;
}

// ==========================================
// 辅助测试框架
// ==========================================

void runMatrixExperiment(int n, int iterations) {
    vector<int> mat(n * n, 1); // 简单初始化为固定值
    vector<int> vec(n, 2);
    vector<int> res1(n, 0), res2(n, 0);

    // 测试平凡算法
    auto start1 = high_resolution_clock::now();
    for (int k = 0; k < iterations; ++k) {
        matrixColumnDotProductTrivial(mat, vec, res1, n);
    }
    auto end1 = high_resolution_clock::now();
    double time1 = duration_cast<nanoseconds>(end1 - start1).count() / 1e6 / iterations;

    // 测试优化算法
    auto start2 = high_resolution_clock::now();
    for (int k = 0; k < iterations; ++k) {
        matrixColumnDotProductOptimized(mat, vec, res2, n);
    }
    auto end2 = high_resolution_clock::now();
    double time2 = duration_cast<nanoseconds>(end2 - start2).count() / 1e6 / iterations;

    // 验证正确性
    bool correct = true;
    for (int i = 0; i < n; ++i) {
        if (res1[i] != res2[i]) { correct = false; break; }
    }

    cout << "矩阵规模: " << n << "x" << n << (correct ? " (结果正确)" : " (结果错误!)") << "\n";
    cout << "  平凡算法平均耗时: " << time1 << " ms\n";
    cout << "  Cache优化平均耗时: " << time2 << " ms\n";
    cout << "  性能提升倍数: " << time1 / time2 << "x\n\n";
}

void runSumExperiment(int n, int iterations) {
    vector<int> arr(n, 1);

    long long sum1 = 0, sum2 = 0;

    auto start1 = high_resolution_clock::now();
    for (int k = 0; k < iterations; ++k) {
        sum1 = arraySumTrivial(arr, n);
    }
    auto end1 = high_resolution_clock::now();
    double time1 = duration_cast<nanoseconds>(end1 - start1).count() / 1e6 / iterations;

    auto start2 = high_resolution_clock::now();
    for (int k = 0; k < iterations; ++k) {
        sum2 = arraySumILP(arr, n);
    }
    auto end2 = high_resolution_clock::now();
    double time2 = duration_cast<nanoseconds>(end2 - start2).count() / 1e6 / iterations;

    cout << "数组规模: " << n << (sum1 == sum2 ? " (结果正确)" : " (结果错误!)") << "\n";
    cout << "  平凡算法平均耗时: " << time1 << " ms\n";
    cout << "  ILP优化平均耗时:  " << time2 << " ms\n";
    cout << "  性能提升倍数: " << time1 / time2 << "x\n\n";
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    cout << "================ 实验一：Cache 优化测试 ================\n";
    // 测试不同规模，观察Cache失效带来的断崖式性能下跌
    vector<int> matrixSizes = {1000, 2000, 5000}; 
    int matIterations = 5; // 多次执行取平均值缓解误差
    for (int size : matrixSizes) {
        runMatrixExperiment(size, matIterations);
    }

    cout << "================ 实验二：指令级并行(ILP)测试 ================\n";
    // 数组求和耗时极短，需要极大数据量和更多迭代次数
    vector<int> arraySizes = {10000000, 50000000, 100000000};
    int arrIterations = 20; 
    for (int size : arraySizes) {
        runSumExperiment(size, arrIterations);
    }
    #ifdef __OPTIMIZE__
    cout << "[警告] 编译器优化已开启！性能测试结果可能无法反映手写代码的底层差异。" << endl;
#else
    cout << "[提示] 编译器未开启优化 (O0)。当前处于纯净状态，适合做算法基准对比测试。" << endl;
#endif
    system("pause");
    return 0;
}