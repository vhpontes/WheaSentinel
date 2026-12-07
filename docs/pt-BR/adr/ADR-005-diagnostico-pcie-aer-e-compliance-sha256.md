# ADR-005: Decodificação PCIe AER e Relatórios de Compliance Assinados com SHA-256

- **Status:** Aceito (Implementado nas versões v1.6.0 e v1.7.0)
- **Contexto:** Auditorias de estabilidade de hardware e processos de RMA exigem evidências verificáveis da identidade da plataforma (placa-mãe, BIOS, versão do SO, UEFI Secure Boot), aderência a políticas térmicas e causas decodificadas de erros PCIe AER (*Advanced Error Reporting*).
- **Decisão:**
  1. Decodificar máscaras hexadecimais ErrorStatus / CorrectableErrorStatus dos eventos WHEA ID 17 em diagnósticos legíveis (Receiver Error, Bad TLP, Bad DLLP, Replay Timer Timeout) e consultar a largura do link PCIe nas propriedades PnP.
  2. Corrigir a leitura S.M.A.R.T. de unidades NVMe abrindo \\.\PhysicalDriveN com GENERIC_READ para que o driver stornvme.sys encaminhe StorageDeviceTemperatureProperty.
  3. Coletar dados SMBIOS e estado do UEFI Secure Boot via Registro, gerar relatório HTML de Compliance e calcular o resumo criptográfico **SHA-256** nativo via Windows CNG (crypt.dll) como selo de integridade da evidência.
- **Consequências:** Geração de artefatos de auditoria verificáveis para qualificação de estações de trabalho, garantias/RMA e conformidade técnica.
