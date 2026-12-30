// Orthographic model maker for LUCID. Distances are metres except for the
// exaggerated vertical scale. World axes are east, north, up.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <glm/glm.hpp>
#include <iostream>
#include <random>
#include <vector>
using namespace glm;
using std::vector;
constexpr float PI = 3.141592654f;
constexpr int N = 128;
constexpr float span = 1024;
const vec3 sun = normalize(vec3(-.95f, -.25f, 1.17f));
const vec3 up(0, 0, 1);
std::mt19937 dice(342);
float rnd() { return std::generate_canonical<float, 24>(dice); }
float noise(float x, float y) {
    return sinf(x + 1.5f * sinf(y * 1.3f)) * .4f + sinf(y * 1.81f - x * .42f) * .35f +
           cosf(x * 3.1f + y * 2.13f) * .25f;
}
float grain(unsigned int i) {
    i ^= i >> 16;
    i *= 0x7feb352d;
    i ^= i >> 15;
    i *= 0x846ca68b;
    i ^= i >> 16;
    return float(i) / 4294967296.f - .5f;
}
struct Camera {
    vec3 axis, right, down, offset;
    Camera(vec3 direction, float width, int w, int h, vec3 centre) : axis(normalize(direction)) {
        right = normalize(cross(up, axis)) * (float(w) / width);
        down = cross(right, axis);
        offset = vec3(w * .5f - dot(centre, right), h * .5f - dot(centre, down), 0);
    }
    vec3 project(vec3 p) const { return vec3(dot(right, p), dot(down, p), dot(axis, p)) + offset; }
};
enum Material { FLOOR, LAND, EDGE, ASPHALT, TRACE, LEAF, WOOD, STONE, POST };
struct Face {
    vec3 a, b, c, color;
    Material mat;
};
vector<Face> mesh;
void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 col, Material m) {
    mesh.push_back({a, b, c, col, m});
    mesh.push_back({c, d, a, col, m});
}
float heights[N][N];
bool hasRoad;
float bed(float x, float y) {
    float u = clamp(x * .2f + 63.5f, 0.f, 126.9999f), v = clamp(y * .2f + 63.5f, 0.f, 126.9999f);
    int i = int(u), j = int(v);
    return mix(mix(heights[j][i], heights[j][i + 1], u - i),
               mix(heights[j + 1][i], heights[j + 1][i + 1], u - i), v - j);
}
float crossing(float y) { return 1.f - expf(-y * y / 576.f); }
float surface(float x, float y) {
    // Layered illustration board. Keep the highway deck flat across both lanes.
    float e = (bed(x, y) - 12.f) * 29.f;
    float tier = fract(e / 2.25f);
    float h = 63 + e + .46f * (smoothstep(.468f, .532f, tier) - tier);
    if (hasRoad) {
        float d = abs(x - 85.f);
        h = mix(h, 63.f + e + 9.f * crossing(y) + .3f, 1.f - smoothstep(9.f, 21.f, d));
    }
    return h;
}
vec3 ground(float x, float y) { return {x, y, surface(x, y)}; }
void terrain() {
    constexpr int tiles = 640;
    for (int j = -tiles / 2; j < tiles / 2; j++) {
        for (int i = -tiles / 2; i < tiles / 2; i++) {
            auto a = ground(i, j), b = ground(i + 1, j), c = ground(i + 1, j + 1),
                 d = ground(i, j + 1);
            quad(a, b, c, d, vec3(238, 230, 210), LAND);
        }
    }
    for (int i = -320; i < 320; i++) {
        for (int k = 0; k < 4; k++) {
            vec3 a = k < 2 ? ground(i, k ? 320 : -320) : ground(k == 2 ? 320 : -320, i);
            vec3 b = k < 2 ? ground(i + 1, k ? 320 : -320) : ground(k == 2 ? 320 : -320, i + 1);
            quad(a, b, vec3(b.x, b.y, 0), vec3(a.x, a.y, 0), vec3(230, 218, 196), EDGE);
        }
    }
}
void stalk(vec3 a, vec3 b, float ra, float rb, vec3 color, Material mat) {
    vec3 v = normalize(b - a);
    vec3 x = normalize(cross(v, vec3(0, 1, 0))), y = cross(v, x);
    auto side = [&](float t) { return x * cosf(t) + y * sinf(t); };
    for (int i = 0; i < 7; i++) {
        vec3 u = side(2 * PI * i / 7), w = side(2 * PI * (i + 1) / 7);
        quad(a + ra * u, a + ra * w, b + rb * w, b + rb * u, color, mat);
        mesh.push_back({b, b + rb * u, b + rb * w, color, mat});
    }
}
void lump(vec3 center, vec3 size, vec3 color, Material mat) {
    // Irregular triangulated crowns and stones.
    vec3 prev[9], row[9];
    float angle = rnd() * PI;
    for (int k = 0; k <= 6; k++) {
        float t = PI * k / 6;
        for (int j = 0; j < 9; j++) {
            float r = angle + 2 * PI * j / 9 + .21f * (k % 2);
            vec3 p(sinf(t) * cosf(r), sinf(t) * sinf(r), cosf(t));
            row[j] = center + size * p * ((k == 0 || k == 6) ? 1.f : .86f + .27f * rnd());
        }
        if (k)
            for (int j = 0; j < 9; j++) {
                int next = (j + 1) % 9;
                quad(prev[j], prev[next], row[next], row[j], color, mat);
            }
        std::copy(row, row + 9, prev);
    }
}
void grove(float x, float y, float h) {
    vec3 root = ground(x, y) - up;
    const vec3 bark(129, 110, 80);
    stalk(root, root + up * h * .74f, h * .043f, h * .012f, bark, WOOD);
    vec3 ivory = mix(vec3(182, 177, 140), vec3(248, 238, 206), rnd());
    float r = h * (.17f + .15f * rnd());
    for (int i = 0; i < 10; i++) {
        float t = i * 2.4f;
        vec3 offset = r * vec3(cosf(t), sinf(t), 0) * (.6f + .48f * rnd()) * (1 - i * .065f);
        vec3 mid = root + up * h * (.48f + i * .046f) + offset;
        if (i < 6)
            stalk(root + up * h * .27f, mid, h * .017f, h * .007f, bark, WOOD);
        lump(mid, vec3(r * .63f, r * .63f, h * .165f), ivory * (.95f + .095f * rnd()), LEAF);
    }
}
void details() {
    // Context only. These model trees and rocks are not hydraulic obstacles.
    vec3 sites[] = {{-250, 192, 58}, {-203, 224, 42},  {-268, 98, 30},  {-178, 113, 25},
                    {-56, 255, 54},  {-98, 198, 30},   {1, 20, 34},     {-30, -10, 18},
                    {-245, -67, 41}, {-204, -185, 20}, {-94, -239, 35}, {18, -170, 30},
                    {24, -205, 24},  {242, -180, 65},  {285, -108, 22}, {225, -16, 33},
                    {249, 33, 20},   {270, 225, 49},   {188, 222, 20},  {5, 283, 20}};
    for (auto s : sites) {
        for (int i = 0; i < int(s.z * .36f); i++) {
            float a = 2 * PI * rnd(), r = sqrtf(rnd()) * s.z;
            float x = s.x + cosf(a) * r, y = s.y + sinf(a) * r;
            if (abs(x) > 300 || abs(y) > 300)
                continue;
            grove(x, y, 8 + 17 * rnd());
        }
        for (int i = 0; i < int(s.z * .85f); i++) {
            float a = 2 * PI * rnd(), r = sqrtf(rnd()) * s.z * 1.5f;
            float x = s.x + cosf(a) * r, y = s.y + sinf(a) * r;
            if (abs(x) > 313 || abs(y) > 313 || abs(x - 85) < 30)
                continue;
            float b = 1 + rnd() * 3;
            lump(ground(x, y), vec3(b, b * .85f, b * .8f),
                 vec3(226, 217, 191) * (.88f + .18f * rnd()), STONE);
        }
    }
    if (hasRoad)
        for (int y = -310; y < 320; y += 20)
            for (float x : {75.6f, 94.4f}) {
                vec3 a = ground(x, y);
                stalk(a, a + up * 2.6f, .52f, .42f, vec3(250, 248, 240), POST);
                stalk(a + up * 1.8f, a + up * 2.37f, .55f, .54f, vec3(60, 55, 41), POST);
            }
}
struct Pixel {
    vec3 pos, normal, color;
    float light = 0, ambient = 0;
    Material mat = FLOOR;
};
struct View {
    int w, h;
    Camera cam;
    vector<float> depth;
    vector<Pixel> pixels;
    View(int W, int H, Camera c, bool visible)
        : w(W), h(H), cam(c), depth(W * H, -1e6f), pixels(visible ? W * H : 0) {}
    template <bool visible> void draw() {
        if (visible) {
            // Intersect camera rays with the tabletop.
            for (int j = 0; j < h; j++)
                for (int i = 0; i < w; i++) {
                    vec3 p = ((i + .5f - cam.offset.x) * cam.right +
                              (j + .5f - cam.offset.y) * cam.down) /
                             dot(cam.right, cam.right);
                    p -= cam.axis * (p.z / cam.axis.z);
                    pixels[j * w + i] = {p, up, vec3(249, 248, 244)};
                }
        }
        for (auto &f : mesh) {
            vec3 a = cam.project(f.a), b = cam.project(f.b), c = cam.project(f.c);
            vec3 lo = min(min(a, b), c), hi = max(max(a, b), c);
            int x0 = std::max(0, int(ceilf(lo.x - .5f))), y0 = std::max(0, int(ceilf(lo.y - .5f)));
            int x1 = std::min(w - 1, int(hi.x - .5f)), y1 = std::min(h - 1, int(hi.y - .5f));
            if (x1 < x0 || y1 < y0)
                continue;
            vec3 u = b - a, v = c - a;
            float det = u.x * v.y - u.y * v.x;
            if (abs(det) < 1e-8f)
                continue;
            vec3 n;
            if (visible) {
                n = normalize(cross(f.b - f.a, f.c - f.a));
                if (dot(n, cam.axis) < 0)
                    n = -n;
            }
            for (int j = y0; j <= y1; j++)
                for (int i = x0; i <= x1; i++) {
                    float x = i + .5f - a.x, y = j + .5f - a.y;
                    float s = (x * v.y - y * v.x) / det, t = (y * u.x - x * u.y) / det;
                    if (s < -.00001f || t < -.00001f || s + t > 1.00001f)
                        continue;
                    float d = a.z + s * u.z + t * v.z;
                    int k = j * w + i;
                    if (d <= depth[k])
                        continue;
                    depth[k] = d;
                    if (visible)
                        pixels[k] = {
                            f.a + (f.b - f.a) * s + (f.c - f.a) * t, n, f.color, 0, 0, f.mat};
                }
        }
    }
};
void shade(View &eye, int samples) {
    // Integrate a broad key light and sky visibility with orthographic shadow maps.
    for (int k = 0; k < samples * 2; k++) {
        float phi = k * 2.399963f;
        vec3 dir;
        bool sky = k >= samples;
        if (sky) {
            float z = (k - samples + .5f) / samples;
            dir = {sqrtf(1 - z * z) * cosf(phi), sqrtf(1 - z * z) * sinf(phi), z};
        } else {
            float a = .225f * sqrtf((k + .5f) / samples);
            dir = normalize(sun + a * vec3(cosf(phi), sinf(phi), .4f * cosf(phi)));
        }
        int size = sky ? 1024 : 1792;
        View shadow(size, size, Camera(dir, 950, size, size, up * 40.f), false);
        shadow.draw<false>();
#pragma omp parallel for schedule(static)
        for (int i = 0; i < int(eye.pixels.size()); i++) {
            auto &p = eye.pixels[i];
            if (p.mat == FLOOR)
                continue;
            vec3 q = shadow.cam.project(p.pos + p.normal * (sky ? .68f : .36f));
            if (q.x < 0 || q.y < 0 || q.x >= size || q.y >= size)
                continue;
            float delta = shadow.depth[int(q.y) * size + int(q.x)] - q.z;
            if (sky) {
                if (delta > .46f)
                    p.ambient +=
                        std::max(0.f, dot(p.normal, dir)) * expf(-delta / 32.f) * 2.f / samples;
            } else if (delta > .15f)
                p.light += 1.f / samples;
        }
    }
}
using byte = unsigned char;
byte channel(float v) { return byte(clamp(v + .5f, 0.f, 255.f)); }
struct Output {
    byte r, g, b, h, m, l;
};
Output finish(Pixel p, int i) {
    float x = p.pos.x, y = p.pos.y, z = p.pos.z;
    if (p.mat == FLOOR) {
        // Contact shadow plus a softer offset penumbra on the paper.
        auto dist = [](float a, float b) {
            return length(max(abs(vec2(a, b)) - vec2(319), vec2(0)));
        };
        float weight = .21f * expf(-dist(x, y) / 7.f) + .18f * expf(-dist(x - 13, y - 6) / 24.f) +
                       .08f * expf(-dist(x - 34, y - 12) / 45.f);
        return {61, 45, 21, 0, 0, channel(weight * 255)};
    }
    float grain1 = grain(i);
    float paper = noise(x * .8f, y * .7f) * 3.f + grain1 * 11.f;
    vec3 col = p.color;
    float wet = 0;
    if (p.mat == LAND) {
        wet = 1;
        float d = abs(x - 85);
        if (hasRoad && d < 9.6f) {
            col = vec3(72, 77, 77);
            if (d > 8.55f)
                col = vec3(188, 184, 170);
            if ((d > 7.4f && d < 7.95f) || (d < .49f && mod(y + 1000, 12.f) < 6.7f))
                col = vec3(252, 247, 216);
            paper *= 1.9f;
            wet = 1;
        } else {
            // A fine ink contour is printed at the lip of each layer.
            float tier = fract((bed(x, y) - 12) * 29 / 2.25f);
            float lip = 1 - smoothstep(.009f, .039f, abs(tier - .475f));
            col -= lip * vec3(41, 46, 50);
            if (!hasRoad && d < .95f && mod(y + 1000, 16.f) < 9.f)
                col *= .48f;
        }
    } else if (p.mat == EDGE) {
        float seam = 1 - smoothstep(.012f, .055f, abs(fract(z / 4.5f) - .5f));
        col *= .99f - .19f * seam + .025f * sinf(floor(z / 4.5f) * 61.f);
        col *= 1.f - .16f * expf(-z / 6.f);
        paper += 3 * noise((x + y) * .12f, z * 1.3f);
    }
    float lambert = std::max(0.f, dot(p.normal, sun));
    float direct = (1.f - p.light) * lambert;
    float exposure = .72f + .12f * p.normal.z + .27f * direct - .36f * p.ambient;
    if (p.mat == LEAF || p.mat == STONE)
        exposure = .68f + .08f * p.normal.z + .4f * direct - .33f * p.ambient;
    col = col * exposure + paper;
    // Projected height, material and irradiance let the browser place the
    // recorded water field on this exact surface without a GPU context.
    float ripple = noise((x + .65f * y) * .23f, (y - .65f * x) * 1.45f);
    float caustic = powf(std::max(ripple, 0.f), 4.f);
    float waterLight =
        130 - 45 * p.light - 49 * p.ambient + 8 * ripple + 70 * caustic + grain1 * 12;
    return {channel(col.r), channel(col.g),     channel(col.b),
            channel(z * 2), channel(wet * 255), channel(waterLight)};
}
int main(int argc, char **argv) {
    if (argc != 6) {
        std::cerr << "usage: bake bed.f32 road width samples prefix\n";
        return 1;
    }
    std::ifstream input(argv[1], std::ios::binary);
    if (!input.read((char *)heights, sizeof heights))
        return 2;
    hasRoad = std::atoi(argv[2]);
    int w = std::atoi(argv[3]), h = w * 5 / 8;
    float a = 34 * PI / 180, b = 30 * PI / 180;
    Camera camera({sinf(a) * cosf(b), -cosf(a) * cosf(b), sinf(b)}, span, w, h, up * 46.f);
    terrain();
    details();
    View eye(w, h, camera, true);
    eye.draw<true>();
    shade(eye, std::atoi(argv[4]));
    vector<Output> out(w * h);
#pragma omp parallel for schedule(static)
    for (int i = 0; i < w * h; i++)
        out[i] = finish(eye.pixels[i], i);
    std::string prefix(argv[5]);
    std::ofstream file(prefix + ".raw", std::ios::binary);
    if (!file.write((char *)out.data(), out.size() * sizeof(Output)))
        return 3;
    std::ofstream meta(prefix + ".txt");
    for (float x : {62.5f, 107.5f}) {
        vec3 p = camera.project(ground(x, 102.5f));
        meta << p.x / w << " " << p.y / h << "\n";
    }
    for (auto v : {camera.right, camera.down, camera.axis, camera.offset})
        meta << v.x << " " << v.y << " " << v.z << "\n";
    // Quarter-metre height accuracy for reprojecting a selected grid cell.
    std::ofstream coordinates(prefix + ".elevation", std::ios::binary);
    for (int row = 0; row < N; row++)
        for (int col = 0; col < N; col++)
            coordinates.put(channel(surface((col - 63.5f) * 5, (row - 63.5f) * 5) * 2));
    return 0;
}
