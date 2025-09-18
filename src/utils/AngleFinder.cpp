// AngleFinder.cpp

#include <utils/AngleFinder.h>
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <tuple>
#include <chrono>

// 构造函数实现
AngleFinder::AngleFinder(const std::string& csv_file_path) {
    try {
        auto start = std::chrono::high_resolution_clock::now();
        std::cout << "正在准备数据结构..." << std::endl;
        loadAndPrepareData(csv_file_path);
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> diff = end - start;
        std::cout << "数据结构准备完毕，耗时: " << diff.count() << " 秒" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "初始化AngleFinder时发生错误: " << e.what() << std::endl;
        throw;
    }
}

// 数据加载与预处理
void AngleFinder::loadAndPrepareData(const std::string& csv_file_path) {
    std::ifstream file(csv_file_path);
    if (!file.is_open()) {
        throw std::runtime_error("无法打开文件: " + csv_file_path);
    }

    // 1. 将CSV数据读入一个临时结构体向量中，以便排序
    std::vector<std::tuple<float, float, float, float>> temp_data;
    std::string line;
    std::getline(file, line); // 跳过表头

    // ==================== BUG FIX START ====================
    // 使用更健壮、标准的CSV解析方法
    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string v_u3_str, v_u4_str, h_angle_str, v_angle_str;

        // 步骤 A: 将每一行的各个字段用 getline 读入单独的字符串
        if (std::getline(ss, v_u3_str, ',') &&
            std::getline(ss, v_u4_str, ',') &&
            std::getline(ss, h_angle_str, ',') &&
            std::getline(ss, v_angle_str))
        {
            try {
                // 步骤 B: 将每个字符串独立地转换为 float
                // 这种方法可以正确处理各种格式和空格
                float v_u3 = std::stof(v_u3_str);
                float v_u4 = std::stof(v_u4_str);
                float h_angle = std::stof(h_angle_str);
                float v_angle = std::stof(v_angle_str);

                temp_data.emplace_back(v_u3, v_u4, h_angle, v_angle);
            } catch (const std::invalid_argument& ia) {
                // 如果某个字段不是有效的数字，则跳过该行并打印警告
                std::cerr << "警告: 跳过格式错误的行: " << line << " (" << ia.what() << ")" << std::endl;
            } catch (const std::out_of_range& oor) {
                // 如果数字超出float范围，也跳过该行
                std::cerr << "警告: 跳过值越界的行: " << line << " (" << oor.what() << ")" << std::endl;
            }
        }
    }


    // 核心步骤：排序，与Numba版本逻辑一致
    std::sort(temp_data.begin(), temp_data.end());

    // 将排好序的数据解包到最终的列向量中
    size_t total_rows = temp_data.size();
    m_v_u4_col.reserve(total_rows);
    m_h_angle_col.reserve(total_rows);
    m_v_angle_col.reserve(total_rows);
    std::vector<float> v_u3_col;
    v_u3_col.reserve(total_rows);

    for (const auto& t : temp_data) {
        v_u3_col.push_back(std::get<0>(t));
        m_v_u4_col.push_back(std::get<1>(t));
        m_h_angle_col.push_back(std::get<2>(t));
        m_v_angle_col.push_back(std::get<3>(t));
    }

    // 4. 构建 "索引的索引" (m_lookup_indices)
    if (v_u3_col.empty()) return;

    float current_v_u3 = v_u3_col[0];
    size_t start_index = 0;
    for (size_t i = 1; i < total_rows; ++i) {
        if (v_u3_col[i] != current_v_u3) {
            m_lookup_indices[current_v_u3] = {start_index, i};
            current_v_u3 = v_u3_col[i];
            start_index = i;
        }
    }
    m_lookup_indices[current_v_u3] = {start_index, total_rows};
}

// 单点查找函数
std::optional<AngleResult> AngleFinder::findAngles(float v_u3, float v_u4) const {
    // 步骤1: 使用哈希表快速定位v_u3所在的数据范围 (O(1) average)
    auto it = m_lookup_indices.find(v_u3);
    if (it == m_lookup_indices.end()) {
        return std::nullopt; // 未找到v_u3
    }

    const auto& range = it->second;
    size_t start = range.first;
    size_t end = range.second;

    // 步骤2: 在v_u4的有序子范围上执行二分查找 (O(log N))
    auto search_it_begin = m_v_u4_col.begin() + start;
    auto search_it_end = m_v_u4_col.begin() + end;
    auto lower = std::lower_bound(search_it_begin, search_it_end, v_u4);

    // 步骤3: 检查是否精确匹配
    if (lower != search_it_end && *lower == v_u4) {
        size_t index = std::distance(m_v_u4_col.begin(), lower);
        return AngleResult{v_u3, v_u4, m_h_angle_col[index], m_v_angle_col[index], true};
    }

    return std::nullopt; // 在v_u4子范围中未找到
}

// (可选) 批量查找的实现
std::vector<AngleResult> AngleFinder::findAnglesBatch(const std::vector<std::pair<float, float>>& points) const {
    std::vector<AngleResult> results;
    results.reserve(points.size());
    for(const auto& p : points) {
        if(auto result = findAngles(p.first, p.second); result) {
            results.push_back(*result);
        } else {
            results.push_back({p.first, p.second, 0.0f, 0.0f, false});
        }
    }
    return results;
}