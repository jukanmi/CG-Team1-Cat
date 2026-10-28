// Phong 정점 셰이더
// - 입력: layout(location=0) vec4 vPosition, 1 vec3 vNormal, 2 vec2 vTexCoord
// - uniform: model, view, projection, (섀도용) lightSpaceMatrix
// - 출력: 월드 위치, 월드 법선(transpose(inverse(mat3(model)))), UV, 광원 공간 위치
