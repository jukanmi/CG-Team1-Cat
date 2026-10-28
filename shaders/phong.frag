// Phong / Blinn-Phong 프래그먼트 셰이더
// - 방향광: lightDir, lightColor, lightIntensity, lightOn
// - 재질: useTexture ? texture(tex, uv) : segColor (Kd), 스펙큘러, shininess
// - 섀도: shadowMap 샘플링 + bias, PCF
// - 선택 하이라이트: highlight uniform이면 색 덧입히기
