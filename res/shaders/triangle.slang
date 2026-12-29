struct VertexOutput {
  float4 position : SV_Position;
  float3 color : COLOR0;
};

struct FragmentOutput {
  float4 color_attachment0 : SV_Target0;
};

[shader("vertex")]
VertexOutput vertexMain(uint vertexId: SV_VertexID) {

  static const float2 positions[3] = {
    float2(0.0, -0.5),
    float2(0.5, 0.5),
    float2(-0.5, 0.5),
  };

  static const float3 colors[3] = {
    float3(1.0, 0.0, 0.0),
    float3(0.0, 1.0, 0.0),
    float3(0.0, 0.0, 1.0),
  };

  VertexOutput output;
  output.position = float4(positions[vertexId], 0.0, 1.0);
  output.color = colors[vertexId];
  return output;
}

[shader("fragment")]
FragmentOutput fragmentMain(VertexOutput input) {
  FragmentOutput out;
  out.color_attachment0 = float4(input.color, 1.0);
  return out;
}
