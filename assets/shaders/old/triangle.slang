#include "lib.slang"

static V3 triangle[] = {
  V3(-0.5, -0.5, 0),
  V3(0.5, -0.5, 0),
  V3(0.0, 0.5, 0),
};

VS_Entry VSOutput vs_main(VSInput in) {
  VSOutput o;
  V4 pos = V4(triangle[in.vert_id], 1);
  o.pos = st.projection_view * st.mat * pos;
  return o;
}

FS_Entry V4 fs_main(VSOutput in) {
  return V4(1.0, 0.0, 0.0, 1.0);
}

