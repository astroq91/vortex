#version 450

layout (location = 0) out vec4 outColor;

layout (push_constant) uniform constants {
    vec2 resolution;
    float time;
} c;

float sdSphere(vec3 p, float s) {
    return length(p) - s;
}

float sdBox(vec3 p, vec3 b) {
    vec3 q = abs(p) - b;
    return length(max(q, 0.)) + min(max(q.x, max(q.y, q.z)), 0.);
}

float sdTorus( vec3 p, vec2 t )
{
  vec2 q = vec2(length(p.xz)-t.x,p.y);
  return length(q)-t.y;
}

float smin(float a, float b, float k) {
    float h = max(k - abs(a - b), 0.) / k;
    return min(a, b) - h*h*h*k*(1. / 6.);
}

mat2 rot2D(float angle) {
    float s = sin(angle);
    float c = cos(angle);
    return mat2(c, -s, s, c);
}

float map(vec3 p) {
    p.z -= c.time * .4;

    p = fract(p) - .5;

    float box = sdBox(p, vec3(.1));
    float sphere = sdSphere(p, .1);

    p.yz *= rot2D(3.14 / 2.); // rotate 90 degrees around x axis

    float torus = sdTorus(p, vec2(.15, .05));

    return torus;
}

vec3 palette(float t) {
    vec3 a = vec3(0.5, 0.5, 0.5);
    vec3 b = vec3(0.5, 0.5, 0.5);
    vec3 c = vec3(1.0, 1.0, 1.0);
    vec3 d = vec3(0.263, 0.416, 0.557);

    return a + b * cos(6.28318 * (c * t + d));
}

void main() {
    vec2 uv = (gl_FragCoord.xy * 2. - c.resolution.xy) / c.resolution.y;

    // Initialization
    vec3 ro = vec3(0, 0, 3); // ray origin
    vec3 rd = normalize(vec3(uv, -1)); // ray direction
    vec3 col = vec3(0); // final pixel color

    float t = 0.; // total distance travelled


    for (int i = 0; i < 80; i++) {
        // Ray marching
        vec3 p = ro + rd * t;

        p.y += sin(t) * .35;
    
        float d = map(p); // current distance in scene
        t += d;

        if (d < .001 || d > 100.) break;
    }

    col = palette(t * .1);
    
    outColor = vec4(col, 1); 
}
