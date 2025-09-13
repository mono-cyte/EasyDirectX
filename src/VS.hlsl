struct VertexIn {
  float3 pos : POSITION;
  float4 color : COLOR;
};

struct VertexOut {
  float4 pos : SV_POSITION;
  float4 color : COLOR;
};

/*
常量缓冲区:
  在EasyDirectX代码中初始化时, 由 UpdateSubresource 函数将数据传入GPU
  对应到此ConstantBuffer
*/
cbuffer ConstantBuffer : register(b0) // 绑定到槽位0
{
  matrix worldMatrix;      // 世界矩阵 (对应UpdateSubresource的slot 0)
  matrix viewMatrix;       // 视图矩阵 (对应UpdateSubresource的slot 1)
  matrix projectionMatrix; // 投影矩阵 (对应UpdateSubresource的slot 2)
};

VertexOut main(VertexIn input) {
  VertexOut output;

  // 执行坐标变换
  float4 worldPosition = mul(worldMatrix, float4(input.pos, 1.0f));
  float4 viewPosition = mul(viewMatrix, worldPosition);
  float4 clipPosition = mul(projectionMatrix, viewPosition);

  output.pos = clipPosition;
  output.color = input.color;
  return output;
};