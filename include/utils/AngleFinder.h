//
// Created by WUXIANGCHAO on 9/17/2025.
//

#ifndef CIBITMEMSLIDAR_ANGLEFINDER_H
#define CIBITMEMSLIDAR_ANGLEFINDER_H

// AngleFinder.h

#ifndef ANGLE_FINDER_H
#define ANGLE_FINDER_H

#include <string>
#include <vector>
#include <unordered_map>
#include <optional> // 用于返回可能不存在的值

// 定义一个结构体来清晰地表示查找结果
struct AngleResult {
    float v_u3;
    float v_u4;
    float horizontal_angle;
    float vertical_angle;
    bool found;
};

class AngleFinder {
public:
    // 构造函数，接受CSV文件路径
    // 注意：为了获得最佳性能，建议将Excel文件预先转换为简单的CSV格式
    explicit AngleFinder(const std::string& csv_file_path);

    // 核心查找函数
    // 使用 std::optional 作为返回值，这是一种现代且安全的C++方式
    // 来表示一个值可能存在也可能不存在。
    std::optional<AngleResult> findAngles(float v_u3, float v_u4) const;

    // (可选) 批量查找版本，性能更高
    std::vector<AngleResult> findAnglesBatch(const std::vector<std::pair<float, float>>& points) const;

private:
    void loadAndPrepareData(const std::string& csv_file_path);

    // 核心数据结构
    // 1. "索引的索引"，提供从 V_U3 到数据范围的 O(1) 查找
    std::unordered_map<float, std::pair<size_t, size_t>> m_lookup_indices;

    // 2. 连续存储的列数据，优化缓存局部性
    std::vector<float> m_v_u4_col;
    std::vector<float> m_h_angle_col;
    std::vector<float> m_v_angle_col;
};

#endif // ANGLE_FINDER_H

#endif //CIBITMEMSLIDAR_ANGLEFINDER_H