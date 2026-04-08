# SQL Demo App

브라우저에서 SQL 처리 흐름을 설명하기 위한 시각화 데모입니다. 실제 엔진은 `../engine` 아래의 C CLI 프로그램이고, 이 프론트는 그 흐름을 설명하는 보조 화면입니다.

## 핵심 기능

- SQL 입력 또는 `.sql` 파일 업로드
- `INSERT`, `SELECT *`, `SELECT col1, col2` 시각화
- 직접 SQL 수정 후 수동 실행
- 토큰 표시
- 파싱 결과 표시
- `engine/db/users.csv` before / after 비교
- CLI 출력 시뮬레이션
- 샘플 데이터 시드 버튼

## 열기

가장 간단한 방법:

```powershell
start .\frontend\index.html
```

또는 정적 서버로 열기:

```powershell
python -m http.server 8000
```

그 뒤 브라우저에서 아래 주소로 접속:

[http://localhost:8000/frontend/](http://localhost:8000/frontend/)

발표용 빠른 링크 예시:

- INSERT 자동 시연: [http://localhost:8000/frontend/?sample=insert&autorun=1](http://localhost:8000/frontend/?sample=insert&autorun=1)
- SELECT 자동 시연: [http://localhost:8000/frontend/?sample=selectAll&seed=basic&autorun=1](http://localhost:8000/frontend/?sample=selectAll&seed=basic&autorun=1)

일반 모드에서는 프리셋 버튼 외에도:

- `SQL 실행`: 에디터에 직접 적은 문장 실행
- `샘플 데이터 채우기`: `SELECT` 시연용 row 준비
- `Ctrl+Enter`: 키보드로 바로 실행

## Frontend Check

```powershell
.\frontend\tests\run_frontend_checks.ps1
```
